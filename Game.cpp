#include "stdafx.h"
#include "DALIDs.h"
#include "Game.h"
#include "GRaceStatus.h"
#include "Interfaces.h"
#include "PresetCar.h"
#include "GCareer.h"
#include "ArcadeCareer.h"
#include "DebugLog.h"
#include "CodeCaves.h"
#include "Settings.h"
#include "PVehicle.h"
#include "FEngHud.h"
#include "InGameFunctions.h"
#include "ScreenPrintf.h"
#include "ArcadePresets.h"
#include "VideoSettings.h"
#include "GlobalVariables.h"
#include "UserProfile.h"
#include "FEOptionsStateManager.h"
#include "GRaceDatabase.h"
#include "IVehicle.h"
#include "IVehicleAI.h"
#include "DALManager.h"
#include "CAnimChooser.h"
#include "DriftScoring.h"

static void* GetDriftScoring() { return ((void*(__thiscall*)(void*))GRACEDATABASE_GETDRIFTSCORING)(*(void**)_GRaceDatabase); }

// Lua: Game.PlayFinishCamera(WinScene, LoseScene)
// GVR binds this to an empty function (it plays its own finish camera from GvrCheckpoint banners). Port of PC Game_PlayFinishCamera.
unsigned int Game_PlayFinishCamera(const char* WinScene, const char* LoseScene)
{
	return NIS_Play(0, CAnimChooser_PlayerWon() ? WinScene : LoseScene, "FinishCam", 0, "", "");
}

static bool __cdecl IsFinishCameraForResult(bool CameraForWin)
{
	return CameraForWin == CAnimChooser_PlayerWon();
}

enum : DWORD { ASM_448692 = ADDR(0x448692), ASM_44876B = ADDR(0x44876B) };
// 0x448688
void __declspec(naked) CompareFinishCamNIS_WonCodeCave()
{
	__asm
	{
		movzx eax, byte ptr [edx + 4]
		push eax
		call IsFinishCameraForResult
		add esp, 4
		test al, al
		jz WrongCamera

		push ASM_448692
		retn

	WrongCamera:
		push ASM_44876B
		retn
	}
}

// Game.NotifyCheckpointReached (Lua binding), port of PC
// GVR's version takes the trigger instead of the checkpoint index and only counts it through its own checkpoint banner handling.
void Game_NotifyCheckpointReached(ISimable* Simable, int Checkpoint)
{
	GRaceStatus* RaceStatus = GetRaceStatus();
	int RacerIndex = Game_GetRacerIndex(Simable) - 1;
	if (!RaceStatus || RacerIndex < 0) return;

	GRacerInfo* RacerInfo = &RaceStatus->mRacerInfo[RacerIndex];
	float Time = (float)GRacerInfo_GetRaceTime(RacerInfo);
	GRaceStatus_SetCheckpointTime(RaceStatus, RacerInfo->mLapsCompleted, Checkpoint, RacerIndex, Time);
	GRacerInfo_StartCheckpoint(RacerInfo, Checkpoint);
}

// GVR's Game.NotifyCheckpointReached (0x60E290) takes the trigger, and reads it without a null check
#define GAME_NOTIFYCHECKPOINTREACHED_GVR ADDR(0x60E290)
#define LUABIND_GAMEFUNCTION_ISIMABLE_GRUNTIMEINSTANCE ADDR(0x6165A0) // usercall: ebx = name, esi = lua_State, stack: function, table name
#define LUABIND_GAMEFUNCTION_ISIMABLE_INT ADDR(0x616650) // Same, the binder of Game.NotifyLapFinished
#define _GameplayLuaManager ADDR(0xA1EAF0) // +4: the lua_State GameplayActivity binds the Game functions to (GameplayActivity::GameplayActivity, 0x70DD20)

static void Game_NotifyCheckpointReached_GVR(ISimable* Simable, void* Trigger)
{
	if (!Trigger) return; // The PC race script passes a checkpoint index
	((void(*)(ISimable*, void*))GAME_NOTIFYCHECKPOINTREACHED_GVR)(Simable, Trigger);
}

// The gameplay Lua state binds Game.NotifyCheckpointReached once, when it's created (LuaBindery::BindCustomMethods): with whichever race logic was on then.
// Arcade Career switches the race logic during the race load, so the binding is redone to match.
void Game_BindNotifyCheckpointReached(bool UsePCRaceLogic)
{
	DWORD Manager = *(DWORD*)_GameplayLuaManager;
	if (!Manager || !*(DWORD*)(Manager + 4)) return;
	DWORD LuaState = *(DWORD*)(Manager + 4);
	DWORD Binder = UsePCRaceLogic ? LUABIND_GAMEFUNCTION_ISIMABLE_INT : LUABIND_GAMEFUNCTION_ISIMABLE_GRUNTIMEINSTANCE;
	void* Function = UsePCRaceLogic ? (void*)Game_NotifyCheckpointReached : (void*)Game_NotifyCheckpointReached_GVR;
	static const char* Name = "NotifyCheckpointReached";
	static const char* Table = "Game";
	_asm
	{
		push ebx
		push esi
		mov ebx, Name
		mov esi, LuaState
		push Table
		push Function
		call Binder
		add esp, 8
		pop esi
		pop ebx
	}
}

// Port of PC Game_SetRacerGoal (Lua Game.SetRacerGoal), GVR stubbed it: points the racer's AI target at the goal trigger.
// Without it no racer is "racing" (IPerpetrator::IsRacing), so wingmen find no block target (crew tutorial blocker lesson).
void Game_SetRacerGoal(int RacerIndex, GTrigger* GoalTrigger)
{
	if (!GoalTrigger) return;

	GRaceStatus* RaceStatus = GetRaceStatus();
	void* SimableHandle = RaceStatus->mRacerInfo[RacerIndex - 1].mhSimable;
	if (!SimableHandle) return;

	ISimable* Simable = FindSimable(SimableHandle);
	if (!Simable) return;

	IVehicleAI* VehicleAI = (IVehicleAI*)Simable->Find(IVehicleAI_IHandle);
	if (VehicleAI)
	{
		AITarget_Aquire(VehicleAI->GetTarget(), GoalTrigger->mWorldTrigger.Position, GoalTrigger->mDirection, false); // GTrigger::GetPosition
		AIPathFinder_Cancel(VehicleAI->GetPathFinder());
	}

	if (Simable->GetPlayer() == Game_GetFirstPlayer(1)) GRaceStatus_SetNextCheckpointPos(RaceStatus, GoalTrigger);
}

// Port of PC sub_65DE20: spawns the player's wingman through the crew manager and adds it to the race
void Game_SpawnPlayerWingman(int PlayerIndex, bool IsCareer, bool IsTutorial)
{
	ICrewMgr* CrewMgr = *(ICrewMgr**)_ICrewMgr;
	if (!CrewMgr) return;

	Hash CrewKey = 0;
	if (IsCareer)
	{
		if (IsTutorial) CrewKey = *(Hash*)_KEY_NIKKI;
		else DALManager_GetInt((void*)_gTheDALManager, DAL_CAREER_CURRENT_WINGMAN, (int*)&CrewKey, -1, -1, -1); // Career wingman
	}
	else DALManager_GetInt((void*)_gTheDALManager, DAL_OPTIONS_CURRENT_WINGMAN, (int*)&CrewKey, PlayerIndex, -1, -1); // Quick race wingman

	GCareer* CareerObj = GetCareer();
	GCrewMember* CrewMember = nullptr;
	if (CareerObj)
	{
		DWORD* Node = nullptr;
		Hash Key = CrewKey;
		Node = *GCareer_IsCrewMemberForPlayer(&CareerObj->mCrewMembers, &Node, &Key);
		if (Node != (DWORD*)&CareerObj->mCrewMembers.mAnchor) CrewMember = (GCrewMember*)Node[5];
	}

	eWingmanRole Role = ROLE_UNKNOWN;
	if (CrewMember)
	{
		int* RoleAttrib = (int*)CrewMember->mGameplay.GetPtr(0x93B532B8);
		if (!RoleAttrib) RoleAttrib = (int*)Attrib_DefaultDataArea(4);
		switch (*RoleAttrib)
		{
		case 1: Role = ROLE_LEADER; break;
		case 2: Role = ROLE_SPEEDY; break;
		case 3: Role = ROLE_BLOCKY; break;
		case 4: Role = ROLE_PATHY; break;
		}
	}

	int NumPlayers = GetNumPlayers();
	if (!NumPlayers) return;
	IPlayer* Player = GetPlayer(PlayerIndex ? NumPlayers - 1 : 0);
	if (!Player) return;

	ISimable* PlayerSimable = Player->GetSimable();
	if (!PlayerSimable) return;
	IVehicle* Vehicle = (IVehicle*)PlayerSimable->Find(IVehicle_IHandle);
	if (!Vehicle) return;

	int PresetHash = -1;
	if (!*(int*)_SkipFE)
	{
		if (PlayerIndex && !IsCareer)
		{
			DALManager_GetInt((void*)_gTheDALManager, DAL_CREWMEMBER_CREW_CAR, &PresetHash, PlayerIndex, -1, -1);
		}
		else if (CrewMember)
		{
			PresetCar* PresetRide = GCrewMember_GetPresetRide(CrewMember, Vehicle->GetVehicleKey());
			if (PresetRide) PresetHash = FEHashUpper(PresetRide->PresetName);
		}
	}

	CrewMgr->SpawnPlayerWingman(Vehicle, Role, PresetHash, nullptr, nullptr);

	IVehicleAI* VehicleAI = Vehicle->GetAIVehiclePtr();
	if (!VehicleAI) return;
	void* Wingman = VCall<void*>(VehicleAI, 0xC8 / 4);
	GRaceStatus_AddWingmanRacer(Wingman, CrewMember);
}

// 0x619EB0 (Game_InitRacers, after the player racers are added)
// GVR removed the crew wingman spawn here, so crew races and the crew tutorial run without the wingman.
// PC: Game_InitRacers (0x668E34)
bool __fastcall Game_InitRacers_SpawnWingmen(void* OnlineManager, void*)
{
	GRaceStatus* RaceStatus = GetRaceStatus();
	GCareer* CareerObj = GetCareer();
	GRaceParameters* RaceParameters = RaceStatus ? RaceStatus->mRaceParms : nullptr;
	int Mode = RaceStatus ? RaceStatus->mRaceContext : 0;

	if (RaceParameters)
	{
		int RaceType = GRaceParameters_GetRaceType(RaceParameters);
		bool IsCrewRace = (unsigned int)RaceType < 2 || RaceType == 5;

		bool IsCareer = CareerObj && Mode == 3 && RaceType != 16;
		bool IsOnlineRace = OnlineManager_IsOnlineRace(OnlineManager);
		bool IsManyOpponents = GRaceParameters_GetNumOpponents(RaceParameters) > 6;
		bool IsPrologue = IsCareer && CareerObj->mCurrentEventContext == 1;
		bool IsBoss = IsCareer && GRaceParameters_GetIsBossRace(RaceParameters);
		bool IsTutorial = IsCareer && GRaceParameters_GetIsTutorialRace(RaceParameters);
		bool IsCanyonSprint = GRaceParameters_GetIsCanyonSprintRace(RaceParameters);

		bool IsStartupRace = false;
		void* RaceDatabase = *(void**)_GRaceDatabase;
		if (!Mode && RaceDatabase)
		{
			BYTE* StartupRace = GRaceDatabase_GetStartupRace(RaceDatabase);
			if (StartupRace) IsStartupRace = StartupRace[31] == 0;
		}

		void* PlayerVehicle = nullptr;
		if (GetNumPlayers() && GetPlayer(0))
		{
			ISimable* Simable = GetPlayer(0)->GetSimable();
			if (Simable) PlayerVehicle = Simable->Find(IVehicle_IHandle);
		}

		bool IsArcadeCareer = ArcadeCareer::IsRaceActive(); // GVR's career races have no wingman

		if (IsCrewRace && PlayerVehicle && !IsOnlineRace && Mode != 1 && !IsManyOpponents && !IsPrologue && !IsBoss && !IsStartupRace && !IsCanyonSprint && !IsArcadeCareer)
		{
			Game_SpawnPlayerWingman(0, IsCareer, IsTutorial);

			int SecondPlayer = 0;
			DALManager_GetInt((void*)_gTheDALManager, DAL_EVENT_IS_SPLIT_SCREEN, &SecondPlayer, -1, -1, -1);
			if (SecondPlayer) Game_SpawnPlayerWingman(1, IsCareer, IsTutorial);
		}
	}

	return OnlineManager_IsOnlineRace(OnlineManager);
}

// LUABINDERY_NOTIFYRACEFINISHED_PUSH ([Fixes] NotifyRaceFinishedCrashFix): nil is the first player's car, like PC
void __cdecl Game_NotifyRaceFinished_Lua(ISimable* Simable)
{
	if (!Simable && GetNumPlayers() && GetPlayer(0))
	{
		Simable = GetPlayer(0)->GetSimable();
		DebugLog("NotifyRaceFinishedCrashFix: Game.NotifyRaceFinished(nil), the first player's car used");
	}
	if (Simable) Game_NotifyRaceFinished(Simable);
}

// LUABINDERY_ISCREWVEHICLELOADED_PUSH ([Fixes] CrewVehicleLoadedFix): port of PC's Game_IsCrewVehicleLoaded
void __cdecl Game_IsCrewVehicleLoaded()
{
	GCareer* Career = GetCareer();
	if (!Career) return;
	ISimable* Vehicle = GCareer_GetCareerVehicle(Career);
	if (!Vehicle) return;
	void* Renderable = Vehicle->Find(IRenderable_IHandle);
	if (!Renderable || !VCall<bool>(Renderable, 2)) return; // IRenderable: model loaded

	static bool Logged = false;
	if (!Logged) { DebugLog("CrewVehicleLoadedFix: crew vehicle loaded, MLoadingComplete sent"); Logged = true; }
	DWORD Message[4] = { 0x319915CD, 0, sizeof(Message), 0 }; // MLoadingComplete
	Hermes_Message_Enqueue(Message, 0x20D60DBF, 0);
}

void __cdecl Game_DriftResetScore()
{
	void* DriftScoring = *(void**)_GRaceDatabase ? GetDriftScoring() : nullptr;
	if (DebugLogEnabled) DebugLog("Game.DriftResetScore: drift scoring %08X", (DWORD)DriftScoring); // TEMPORARY
	if (DriftScoring) ((void(__thiscall*)(void*))DRIFTSCORING_RESET)(DriftScoring);
}

// [ArcadeCareer] DriftGoalScores: the leading AI drifter finishes at the event's points goal, the others keep their share of it
void __cdecl Game_PrecalculateDriftOpponentScores_Hook()
{
	((void(__cdecl*)())LUA_GAME_PRECALCULATEDRIFTOPPONENTSCORES)();
	int Target = ArcadeCareer::GetPointsTarget();
	void* DriftScoring = *(void**)_GRaceDatabase ? GetDriftScoring() : nullptr;
	if (!ACDriftGoalScores || Target <= 0 || !DriftScoring || !*((bool*)DriftScoring + 8)) return; // +8: AI drifters on

	auto GetScores = [DriftScoring](int RacerId) { return ((int**(__thiscall*)(void*, int*))DRIFTSCORING_AISCORES_GET)((BYTE*)DriftScoring + DRIFTSCORING_AISCORES, &RacerId); }; // vector<int>: begin, end, capacity
	int** Leader = GetScores(2);
	if (Leader[0] == Leader[1] || Leader[1][-1] <= 0) return;
	double Scale = (double)Target / (double)Leader[1][-1];
	if (DebugLogEnabled) DebugLog("Drift AI scores: leader total %d, goal %d", Leader[1][-1], Target); // TEMPORARY
	for (int RacerId = 2; RacerId <= 4; RacerId++)
	{
		int** Scores = GetScores(RacerId);
		for (int* Score = Scores[0]; Score != Scores[1]; Score++) *Score = (int)(*Score * Scale + 0.5);
	}
}

// 0x6091D0 (Game_SetAllStaging, PC: 0x656430)
static int(__cdecl* Game_SetAllStaging)(int) = (int(__cdecl*)(int))ADDR(0x6091D0);
int __cdecl Game_SetAllStaging_Hook(int Staging)
{
	GRaceStatus* RaceStatus = GetRaceStatus();
	GRaceParameters* RaceParms = RaceStatus ? RaceStatus->mRaceParms : nullptr;
	SetAllStagingAtGo = !(BYTE)Staging && !(RaceParms && GRaceParameters_GetIsRollingStart(RaceParms));
	int Result = Game_SetAllStaging(Staging);
	SetAllStagingAtGo = false;
	return Result;
}

bool __cdecl Game_SetTimeOfDay_Hook(void* Race)
{
	TimeOfDaySetByRace = false;
	bool Result = ((bool(__cdecl*)(void*))GAME_SETTIMEOFDAY)(Race);
	if (!TimeOfDaySetByRace) SetRandomTimeOfDay("career race without a time");
	SetTimeOfDayPicked();
	return Result;
}
