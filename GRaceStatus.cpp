#include "stdafx.h"
#include "GRaceStatus.h"
#include "GlobalVariables.h"
#include "DebugLog.h"
#include "Settings.h"
#include "GRaceParameters.h"
#include "GRacerInfo.h"
#include "Interfaces.h"
#include "ArcadeCareer.h"
#include "WRoadNav.h"
#include "WRoadNetwork.h"
#include "UMath.h"
#include "IPlayer.h"
#include "IPerpetrator.h"
#include "DALManager.h"
#include "Sim.h"

// PC 0x61BA70 (GRaceStatus::IsCrewRace): circuits, sprints and race type 5
bool __cdecl GRaceStatus_IsCrewRace()
{
	GRaceStatus* RaceStatus = GetRaceStatus();
	if (!RaceStatus) return false;
	unsigned int RaceType = RaceStatus->mRaceParms ? (unsigned int)GRaceParameters_GetRaceType(RaceStatus->mRaceParms) : (unsigned int)-1;
	return RaceType < 2 || RaceType == 5;
}

void GRaceStatus_CrewRaceFix_Install()
{
	injector::MakeCALL(ISCREWRACE_CALL_GETEVENTISCREWRACE, GRaceStatus_IsCrewRace, true);
	injector::MakeCALL(ISCREWRACE_CALL_STARTRACE_MODIFIERS, GRaceStatus_IsCrewRace, true);
	injector::MakeCALL(ISCREWRACE_CALL_STARTRACE_RACERS, GRaceStatus_IsCrewRace, true);
}

// 0x5F8934 (GRaceStatus::SetRoaming, ELoadingScreenOff)
// GVR draws its loading bar with D3D outside the front end and only removes it in NISActivity::Play, every arcade race starts with an intro NIS.
// Free roam has none, so the bar stayed on screen. Remove it when free roam hides the loading screen.
void* __fastcall SetRoaming_ELoadingScreenOff_Hook(void* Event, void*, int LoadingRequest)
{
	void* Result = hb_SetRoaming_ELoadingScreenOff.fun(Event, LoadingRequest);
	if (FreeRoamLoadingFix) GVRLoadingBar_Release();
	if (ReleaseBrakesAfterRace) *(bool*)_GVRPlayerFinished = false; // The race is over, see GRaceStatus_SetRacing_Hook
	if (DebugLogEnabled) // TEMPORARY: audio pool and cars alive when free roam starts
	{
		DebugLog_AudioPool("at SetRoaming");
		DebugLog_Vehicles("at SetRoaming");
	}
	return Result;
}

// --- Race route: PC (EA) route metrics ---
// GVR replaced EA's race route metrics with its own system (GvrCheckpointData.hoo banners, lopsided races, checkpoints beyond the
// finish line, no lap offset for circuits). These are ports of the PC functions, using the Arcade offsets.
float RaceRouteLapOffset = 0.0f; // Race distance before the start segment of a circuit while it's being marked (PC: GRaceStatus::DetermineSegmentLength arg)

// 0x5F2C1A (GRaceStatus::DetermineSegmentLength, set the race distance of the route nodes)
// GVR dropped the lap offset, so the start segment of a circuit gets the race distances of the start of the lap. Port of PC.
void __stdcall RouteNode_SetRaceDistance_Args(float* Args, float SegmentLength)
{
	if (RaceRouteLapOffset > 0.0f)
	{
		float RaceDistance = Args[0];
		Args[0] = RaceRouteLapOffset - SegmentLength + RaceDistance;
		Args[1] = RaceDistance;
	}
}

enum : DWORD { ASM_5ED960 = ADDR(0x5ED960) };
void __declspec(naked) RouteNode_SetRaceDistanceCodeCave()
{
	_asm
	{
		push ecx
		push dword ptr[esp + 0x38] // Segment length (GRaceStatus::DetermineSegmentLength local)
		lea eax, [esp + 0x10] // Distance and lap offset args
		push eax
		call RouteNode_SetRaceDistance_Args
		pop ecx
		push ASM_5ED960 // Set route node race distance
		retn
	}
}

enum : DWORD { ASM_5F2752 = ADDR(0x5F2752), ASM_5F2774 = ADDR(0x5F2774) };
// 0x5F2748 (GRaceStatus::DetermineSegmentLength, GVR's copy of the segment's road segments)
// GVR copies every road segment of the race segment into a 140 entry array without a limit. Only GVR's DetermineRaceLength reads it.
// EA's segments are longer than GVR's: ex.4.3 (checkpoint race) overflowed it into mSegmentLengths and mRaceDistanceMap and crashed (0x5ECBF0).
void __declspec(naked) GRaceStatus_DetermineSegmentLength_RouteCountCodeCave()
{
	_asm
	{
		cmp ecx, GVRROUTESEGMENTS_MAX
		jle CountOK
		mov ecx, GVRROUTESEGMENTS_MAX
	CountOK:
		mov [esi + 0x265F4], ecx
		cmp ecx, ebx
		jle NoCopy
		push ASM_5F2752 // Copy
		retn
	NoCopy:
		push ASM_5F2774
		retn
	}
}

// GRaceStatus::GetSegmentLength (PC: sub_612FB0)
double __fastcall GRaceStatus_GetSegmentLength(GRaceStatus* RaceStatus, void*, int Segment, int Lap)
{
	float SegmentLength = RaceStatus->mSegmentLengths[Segment];
	if (Lap > 0 && Segment == 0)
		SegmentLength += RaceStatus->fSubsequentLapLength - RaceStatus->fFirstLapLength;
	return SegmentLength;
}

// GRaceStatus::GetLapLength (PC: sub_404290)
double __fastcall GRaceStatus_GetLapLength(GRaceStatus* RaceStatus, void*, int Lap)
{
	return Lap ? RaceStatus->fSubsequentLapLength : RaceStatus->fFirstLapLength;
}

// 0x5FAEA0 (GRacerInfo::Update, lap length used to find the route distance)
// PC uses the lap length for every lap here, not the first lap length.
double __fastcall GRaceStatus_GetRouteLapLength(GRaceStatus* RaceStatus, void*, int)
{
	return RaceStatus->fSubsequentLapLength;
}

int GRaceStatus_GetRaceNumLaps(GRaceStatus* RaceStatus, GRaceParameters* RaceParameters)
{
	if (GRaceParameters_GetRaceType(RaceParameters) == GRACE_TYPE_KNOCKOUT)
		return RaceStatus->mRacerCount + 1;
	return GRaceParameters_GetNumLaps(RaceParameters);
}

// GRaceStatus::DetermineRaceLength (PC: 0x642470)
void __fastcall GRaceStatus_DetermineRaceLength(GRaceStatus* RaceStatus, void*)
{
	RaceStatus->nSpeedTraps = 0;
	RaceStatus->fRaceLength = 0.0f;
	RaceStatus->mNumRaceSegments = 0;
	RaceStatus->fFirstLapLength = 0.0f;
	RaceStatus->fSubsequentLapLength = 0.0f;
	memset(RaceStatus->mSegmentLengths, 0, sizeof(RaceStatus->mSegmentLengths));

	// GVR only
	RaceStatus->GVRNumLopsidedSegments = 0;
	RaceStatus->GVRNumRaceSegmentsOverride = 0;
	memset(RaceStatus->GVRLopsidedSegmentLengths, 0, sizeof(RaceStatus->GVRLopsidedSegmentLengths));

	GRaceStatus_ResetShortcuts(RaceStatus);
	RaceStatus->mRaceRouteFlags = 0;

	void* RoadNetwork = *(void**)_WRoadNetwork;
	EastlMap& RouteList = RaceStatus->mRaceDistanceMap;
	GRaceStatus_RouteList_Clear(&RouteList, RouteList.mAnchor[2]);
	RouteList.mAnchor[0] = RouteList.mAnchor;
	RouteList.mAnchor[1] = RouteList.mAnchor;
	RouteList.mAnchor[2] = nullptr;
	RouteList.mColor = 0;
	RouteList.mnSize = 0;
	WRoadNetwork_ResetRaceRoute(*(void**)_WRoadNetwork);

	GRaceParameters* RaceParameters = RaceStatus->mRaceParms;
	if (!RaceParameters || !GRaceParameters_HasRoute(RaceParameters)) return;

	*(bool*)_IsNotEncounterRace = GRaceParameters_GetRaceType(RaceParameters) != GRACE_TYPE_ENCOUNTER;

	// Route points: start, checkpoints, finish
	int NumCheckpoints = GRaceParameters_GetNumCheckpoints(RaceParameters->mRaceRecord);
	if (NumCheckpoints > 16) NumCheckpoints = 16; // Segment length array size
	int NumPoints = NumCheckpoints + 2;

	float Positions[18][3];
	float Directions[18][3];
	GRaceParameters_GetStartPosition(RaceParameters, Positions[0]);
	GRaceParameters_GetStartDirection(RaceParameters, Directions[0]);
	GRaceParameters_GetFinishPosition(RaceParameters, Positions[NumPoints - 1]);
	GRaceParameters_GetFinishDirection(RaceParameters, Directions[NumPoints - 1]);

	typedef void(__thiscall* GetCheckpointVector_t)(void* RaceParameters, int Index, float* Vector);
	GetCheckpointVector_t* RaceParametersVTable = *(GetCheckpointVector_t**)RaceParameters;
	for (int i = 0; i < NumCheckpoints; i++)
	{
		RaceParametersVTable[0](RaceParameters, i, Positions[i + 1]); // GetCheckpointPosition
		RaceParametersVTable[1](RaceParameters, i, Directions[i + 1]); // GetCheckpointDirection
	}

	// Segments. Circuits also have the finish -> first checkpoint segment (computed first), and the start segment is computed last
	// so its route nodes get the race distance of the end of the lap.
	bool IsLoopingRace = GRaceParameters_GetIsLoopingRace(RaceParameters);
	int NumSegments = IsLoopingRace ? NumPoints : NumPoints - 1;
	RaceStatus->mNumRaceSegments = NumSegments;

	float* SegmentLengths = RaceStatus->mSegmentLengths;
	float RaceDistance = 0.0f;
	for (int i = 0; i < NumSegments; i++)
	{
		int Segment = i;
		bool IsStartSegment = false;
		if (IsLoopingRace)
		{
			if (i == 0) Segment = NumSegments - 1;
			else if (i == NumSegments - 1)
			{
				Segment = 0;
				IsStartSegment = true;
			}
		}

		RaceRouteLapOffset = IsStartSegment ? SegmentLengths[NumPoints - 1] : 0.0f;
		float SegmentLength = (float)GRaceStatus_DetermineSegmentLength(RaceStatus, Positions[0], Directions[0], Segment, Segment % (NumPoints - 1) + 1, RaceDistance, 0, 0);
		SegmentLengths[Segment] = SegmentLength;
		RaceDistance += SegmentLength;
	}
	RaceRouteLapOffset = 0.0f;

	if (IsLoopingRace)
	{
		float LapLength = RaceDistance - SegmentLengths[0];
		float FirstLapLength = RaceDistance - SegmentLengths[NumPoints - 1];
		RaceStatus->fSubsequentLapLength = LapLength;
		RaceStatus->fFirstLapLength = FirstLapLength;
		RaceStatus->fRaceLength = (float)(GRaceStatus_GetRaceNumLaps(RaceStatus, RaceParameters) - 1) * LapLength + FirstLapLength;
	}
	else
	{
		RaceStatus->fRaceLength = RaceDistance;
		RaceStatus->fFirstLapLength = RaceDistance;
		RaceStatus->fSubsequentLapLength = RaceDistance;
	}

	// Mark the road past the finish line as part of the race
	alignas(16) WRoadNav RoadNav;
	WRoadNav_WRoadNav(&RoadNav);
	RoadNav.bCookieTrail = true;
	RoadNav.fNavType = 2;
	WRoadNav_SetPathType(&RoadNav, 7);
	RoadNav.bDecisionFilter = true;
	WRoadNav_InitAtPoint(&RoadNav, Positions[NumPoints - 1], Directions[NumPoints - 1], 1, 1.0f);
	if (RoadNav.fValid)
	{
		WRoadSegment* Segments = *(WRoadSegment**)_WRoadNetwork_Segments;
		for (int i = 0; i < 100; i++)
		{
			WRoadNav_IncNavPosition(&RoadNav, 1.0f, (float*)_UMath_Vector3_Zero, 0, 0);
			WORD& SegmentFlags = Segments[RoadNav.fSegmentInd].fFlags;
			SegmentFlags |= 0x8000;
			if (RoadNav.fNodeInd == 1) SegmentFlags |= 4;
			else SegmentFlags &= ~4;
		}
	}

	// Speedtraps (GVR leaves the list empty)
	int NumSpeedtraps = 0;
	GRuntimeInstance* FirstInstance = *(GRuntimeInstance**)_RuntimeInstances;
	GRuntimeInstance* Instance = FirstInstance;
	while (Instance)
	{
		if (Instance->mFlags & GRUNTIMEINSTANCE_FLAG_SPEEDTRAP)
		{
			BYTE* Value = (BYTE*)Instance->mGameplay.GetPtr(464613140);
			if (!Value) Value = (BYTE*)Attrib_DefaultDataArea(1);
			if (!*Value && NumSpeedtraps < _countof(RaceStatus->aSpeedTraps)) RaceStatus->aSpeedTraps[NumSpeedtraps++] = Instance;
		}

		Instance = Instance->mNext;
		if (Instance == FirstInstance) break;
	}
	RaceStatus->nSpeedTraps = NumSpeedtraps;

	WRoadNetwork_FinishRaceRoute(RoadNetwork);
	GRaceStatus_ProcessRaceRoute(RaceStatus);
	GRaceStatus_MarkRaceRouteJunctions(RaceStatus);
	if (WRoadNetwork_FindUnmarkedShortcut(*(void**)_WRoadNetwork) != -1)
		RaceStatus->mRaceRouteFlags |= 8;

	WRoadNav_dtWRoadNav(&RoadNav);
}

// 0x608DFB (Game_StartRace, call GRaceStatus::DetermineRaceLength)
// GVR code (HUD lap counter etc.) reads the lap count and looping flag from the GvrCheckpointData.hoo globals (defaults: 1 lap, not looping).
// Set them from the race parameters like PC before the race length is computed.
void __fastcall GRaceStatus_DetermineRaceLength_Hook(GRaceStatus* RaceStatus, void*)
{
	GRaceParameters* RaceParameters = RaceStatus->mRaceParms;
	if (RaceParameters && GRaceParameters_GetRaceType(RaceParameters) != GRACE_TYPE_KNOCKOUT) // GVR already uses the race parameters for knockout
	{
		// Arcade Career circuit with GVR checkpoints: GVR's checkpoint data has the laps its finish counts
		int CheckpointLaps = ArcadeCareer::GetCheckpointLaps();
		DebugLog("GRaceStatus: DetermineRaceLength, %d laps, GVR checkpoint laps %d", GRaceParameters_GetNumLaps(RaceParameters), CheckpointLaps); // TEMPORARY
		if (CheckpointLaps > 0 && RaceParameters->mIndex && GRaceParameters_GetIsLoopingRace(RaceParameters) && GRaceParameters_GetNumLaps(RaceParameters) != CheckpointLaps)
		{
			DebugLog("ArcadeCareer: %d laps from GVR's checkpoint data (race: %d)", CheckpointLaps, GRaceParameters_GetNumLaps(RaceParameters));
			GRaceCustom_SetNumLaps(RaceParameters, CheckpointLaps);
		}

		int NumLaps = GRaceParameters_GetNumLaps(RaceParameters);
		*(int*)_GvrNumLaps = NumLaps > 0 ? NumLaps : 1;
		*(bool*)_GvrIsLoopingRace = GRaceParameters_GetIsLoopingRace(RaceParameters);
		*(bool*)_GvrIsLopsidedRace = false;
	}

	GRaceStatus_DetermineRaceLength(RaceStatus, nullptr);
}

// 0x5FB096 (GRacerInfo::Update, percent race complete)
// Port of PC (GRacerInfo::Update). GVR only counts after a GVR banner marks the racer as past the starting line.
// TEMPORARY: Arcade Career AI goes wrong after the first lap. Logs a racer's lap, checkpoint, started and finished state when they change.
static void LogRacerProgress(GRaceStatus* RaceStatus, GRacerInfo* RacerInfo)
{
	static int Last[30][4];
	static void* LastRace = nullptr;
	int Index = (int)(RacerInfo - RaceStatus->mRacerInfo);
	if (Index < 0 || Index >= 30) return;
	if (LastRace != RaceStatus->mRaceParms) { memset(Last, -1, sizeof(Last)); LastRace = RaceStatus->mRaceParms; }
	int Now[4] = { RacerInfo->mLapsCompleted, RacerInfo->mCheckpointsHitThisLap, RacerInfo->GVRCrossedStartingLine, RacerInfo->mFinishedRacing };
	if (!memcmp(Now, Last[Index], sizeof(Now))) return;
	memcpy(Last[Index], Now, sizeof(Now));
	DebugLog("Racer %d %s: lap %d checkpoint %d started %d finished %d, %.1f%%, rank %d, next checkpoint %.0f m", Index, RacerInfo->mName, Now[0], Now[1], Now[2], Now[3],
		RacerInfo->mPctRaceComplete, RacerInfo->mRanking, RacerInfo->mDistToNextCheckpoint);
}

double __fastcall GRaceStatus_UpdatePctRaceComplete_Hook(GRaceStatus* RaceStatus, void*, GRacerInfo* RacerInfo)
{
	if (ArcadeCareer::IsRaceActive()) LogRacerProgress(RaceStatus, RacerInfo); // TEMPORARY
	int Checkpoint = PctRacerInfo == RacerInfo ? PctCheckpoint : RacerInfo->mCheckpointsHitThisLap;
	PctRacerInfo = nullptr;

	float RaceLength = RaceStatus->fRaceLength;
	if (RaceLength > 0.0f)
	{
		GRaceParameters* RaceParameters = RaceStatus->mRaceParms;
		int Lap = RacerInfo->mLapsCompleted;
		float RaceDistance = 0.0f;

		bool CountFirstLap = true;
		if (GRaceParameters_GetIsLoopingRace(RaceParameters))
		{
			if (Lap <= 0) CountFirstLap = false;
			else if (!RacerInfo->mCheckpointsHitThisLap
				&& GRaceParameters_GetNumCheckpoints(RaceParameters->mRaceRecord)
				&& RaceStatus->mNumRaceSegments - Checkpoint == 2)
				Lap--; // Crossed the finish line, but not the first checkpoint yet
		}
		if (CountFirstLap && Lap > 0) RaceDistance = RaceStatus->fFirstLapLength;
		if (Lap > 1) RaceDistance += (float)(Lap - 1) * RaceStatus->fSubsequentLapLength;

		float LapDistance = 0.0f;
		for (int i = 0; i < Checkpoint; i++)
			LapDistance += (float)GRaceStatus_GetSegmentLength(RaceStatus, nullptr, i, Lap);

		float DistToNext = RacerInfo->mDistToNextCheckpoint;
		if (DistToNext != 0.0f)
		{
			float SegmentDistance = (float)GRaceStatus_GetSegmentLength(RaceStatus, nullptr, Checkpoint, Lap) - DistToNext;
			LapDistance += SegmentDistance;
			RaceDistance += LapDistance;

			float LapLength = (float)GRaceStatus_GetLapLength(RaceStatus, nullptr, Lap);
			RacerInfo->mPctLapComplete = LapLength <= 0.0f ? 100.0f : min(max(LapDistance / LapLength, 0.0f), 1.0f) * 100.0f;

			float PctRaceComplete = min(max(RaceDistance / RaceLength, 0.0f), 1.0f) * 100.0f;
			if (SegmentDistance < 0.0f && Lap < 1 && DistToNext > 0.0f)
				PctRaceComplete += 0.01f / (DistToNext + RaceLength);
			RacerInfo->mPctRaceComplete = PctRaceComplete;
		}
	}

	return RacerInfo->mPctRaceComplete;
}

// Port of PC 0x647A60. GVR's is empty, so the racers behind the player never finished: a race won by a crew member had no winner and counted as a loss.
void __fastcall GRaceStatus_FinalizeRaceStats(GRaceStatus* RaceStatus)
{
	if (!RaceStatus || !RaceStatus->mRaceParms) return;
	if (ArcadeCareer::UsesGVRTimer()) return; // GVR's timer ran out: a player who leads but didn't finish must not count as finished

	for (int i = 0; i < RaceStatus->mRacerCount; i++) GRacerInfo_FinalizeRaceStats(&RaceStatus->mRacerInfo[i]);
	if (AdaptiveDifficulty) GRaceStatus_UpdateAdaptiveDifficulty(RaceStatus, nullptr, kAdaptiveGain_FromFinalizeRace, nullptr);
}

// --- Adaptive difficulty ---

static float AdaptiveBonus = 0.0f; // PC: GRaceStatus::fCatchUpAdaptiveBonus

static void SetAdaptiveBonus(float Bonus)
{
	AdaptiveBonus = Bonus;
	injector::WriteMemory<float>(CATCHUP_CAREER_SKILL_MOV + 4, (Bonus + 1.0f) * 0.5f, true);
}

// PC 0x6127F0, when a race's racers are made
void __fastcall GRaceStatus_SyncronizeAdaptiveBonus(GRaceStatus* RaceStatus)
{
	float Bonus = 0.0f;
	if (!ArcadeCareer::UsesGVRTimer()) DALManager_GetFloat((void*)_gTheDALManager, DAL_CAREER_6000, &Bonus, -1, -1, -1);
	SetAdaptiveBonus(Bonus);
	if (RaceStatus->mRaceContext == GRACE_CONTEXT_CAREER) DebugLog("AdaptiveDifficulty: %.3f", Bonus);
}

// PC 0x6127D0
float __fastcall GRaceStatus_GetAdaptiveBonus(GRaceStatus* RaceStatus)
{
	if (AdaptiveBonus != 0.0f && ArcadeCareer::UsesGVRTimer()) SetAdaptiveBonus(0.0f); // The race rules weren't known yet when the racers were made
	return RaceStatus->mRaceContext == GRACE_CONTEXT_CAREER ? AdaptiveBonus : 0.0f;
}

// PC 0x401FB0: how far Value is from Low to High, 0 to 1
static float Ramp(float Value, float Low, float High)
{
	return min(max((Value - Low) / (High - Low), 0.0f), 1.0f);
}

// The player lost, restarted or wrecked their car: Scale by how far behind they were (up to 300 m), and by how much of the race they drove
static float GetLossGain(float MetersBehind, float PctDriven, float Scale, float Base)
{
	return (Ramp(MetersBehind, 0.0f, 300.0f) * Scale + Base) * PctDriven * 0.01f;
}

// PC 0x642970. Only once for each race start
void __fastcall GRaceStatus_UpdateAdaptiveDifficulty(GRaceStatus* RaceStatus, void*, eAdaptiveGainReason Reason, ISimable* Who)
{
	if (!RaceStatus || RaceStatus->mCaluclatedAdaptiveGain) return;
	if (RaceStatus->mRaceContext != GRACE_CONTEXT_CAREER || RaceStatus->mRacerCount < 2 || Sim_GetUserMode() || RaceStatus->mPlayMode != GRACESTATUS_PLAYMODE_RACING) return;
	GRaceParameters* Race = RaceStatus->mRaceParms;
	if (Race && GRaceParameters_GetNoPostRaceScreen(Race)) return;
	if (RaceStatus->fRaceLength <= 0.0f) return;
	if (ArcadeCareer::UsesGVRTimer()) return; // Running out of GVR's time says nothing about the rivals

	int RaceType = Race ? GRaceParameters_GetRaceType(Race) : -1;
	float MetersPerPct = RaceStatus->fRaceLength * 0.01f;
	int NumRacers = min(RaceStatus->mRacerCount, 30);
	bool IsWingman[30];
	bool WingmanWon = false; // 2nd behind a wingman is a win too
	for (int i = 0; i < NumRacers; i++)
	{
		IsWingman[i] = GRacerInfo_GetIsWingman(&RaceStatus->mRacerInfo[i]);
		if (IsWingman[i] && RaceStatus->mRacerInfo[i].mRanking == 1) WingmanWon = true;
	}

	GRacerInfo* PlayerWinner = nullptr;
	GRacerInfo* RivalWinner = nullptr;
	GRacerInfo* KnockedOutPlayer = nullptr;
	for (int i = 0; i < NumRacers; i++)
	{
		if (IsWingman[i]) continue;
		GRacerInfo* Racer = &RaceStatus->mRacerInfo[i];
		bool Won = Racer->mFinishedRacing && (Racer->mRanking == 1 || (WingmanWon && Racer->mRanking == 2));
		if (GRacerInfo_GetIsHuman(Racer))
		{
			if (Racer->mBusted) return;
			if (Won) PlayerWinner = Racer;
			else if (RaceType == GRACE_TYPE_KNOCKOUT_LAPS && Racer->mKnockedOut) KnockedOutPlayer = Racer;
		}
		else if (Won) RivalWinner = Racer;
	}

	float Gain = 0.0f;
	if (Reason == kAdaptiveGain_FromEngineBlown || Reason == kAdaptiveGain_FromVehicleDestroyed || Reason == kAdaptiveGain_FromRestart)
	{
		bool IsRestart = Reason == kAdaptiveGain_FromRestart;
		if (!IsRestart && (!Who || !Who->IsPlayer())) return;

		float PlayerPct = 0.0f, RivalPct = 0.0f;
		for (int i = 0; i < NumRacers; i++)
		{
			GRacerInfo* Racer = &RaceStatus->mRacerInfo[i];
			if (IsWingman[i] || Racer->mKnockedOut || (IsRestart && (Racer->mTotalled || Racer->mEngineBlown))) continue;
			float& Pct = GRacerInfo_GetIsHuman(Racer) ? PlayerPct : RivalPct;
			Pct = max(Pct, Racer->mPctRaceComplete);
		}
		if (RivalPct > PlayerPct && PlayerPct > 0.0f) Gain = GetLossGain((RivalPct - PlayerPct) * MetersPerPct, PlayerPct, -0.4f, 0.0f);
	}
	else if (RaceType == GRACE_TYPE_SPEEDTRAP)
	{
		float PlayerPoints = 0.0f, RivalPoints = 0.0f;
		for (int i = 0; i < NumRacers; i++)
		{
			GRacerInfo* Racer = &RaceStatus->mRacerInfo[i];
			if (!Racer->mFinishedRacing) return; // The points aren't final
			if (IsWingman[i]) continue;
			if (GRacerInfo_GetIsHuman(Racer)) PlayerPoints = Racer->mPointTotal;
			else RivalPoints = max(RivalPoints, Racer->mPointTotal);
		}
		if (PlayerPoints <= 0.0f || RivalPoints <= 0.0f) return;
		float Lead = (PlayerPoints - RivalPoints) / max(PlayerPoints, RivalPoints);
		Gain = Lead > 0.0f ? Ramp(Lead, 0.05f, 0.2f) * 0.2f : Ramp(-Lead, 0.0f, 0.2f) * -0.2f;
	}
	else if (PlayerWinner)
	{
		float RivalPct = 0.0f;
		for (int i = 0; i < NumRacers; i++)
		{
			GRacerInfo* Racer = &RaceStatus->mRacerInfo[i];
			if (IsWingman[i] || Racer == PlayerWinner || Racer->mFinishedRacing || Racer->mTotalled || Racer->mEngineBlown) continue;
			RivalPct = max(RivalPct, Racer->mPctRaceComplete);
		}
		float Lead = (100.0f - RivalPct) * MetersPerPct;
		if (Lead > 0.0f && RivalPct > 0.0f) Gain = Ramp(Lead, 200.0f, 600.0f) * 0.4f;
	}
	else if (RivalWinner)
	{
		bool HasLoser = false;
		for (int i = 0; i < NumRacers; i++)
		{
			GRacerInfo* Racer = &RaceStatus->mRacerInfo[i];
			if (IsWingman[i] || !GRacerInfo_GetIsHuman(Racer) || Racer->mFinishedRacing) continue;
			float Behind = (100.0f - Racer->mPctRaceComplete) * MetersPerPct;
			if (Behind <= 0.0f) continue;
			Gain += GetLossGain(Behind, Racer->mPctRaceComplete, -0.3f, -0.1f);
			HasLoser = true;
		}
		if (!HasLoser) return;
	}
	else if (KnockedOutPlayer)
	{
		// How far from the end of their lap they were
		float LapLength = RaceStatus->fRaceLength / max(GRaceParameters_GetNumLaps(Race), 1);
		float Behind = fmodf((100.0f - KnockedOutPlayer->mPctRaceComplete) * MetersPerPct, LapLength);
		if (Behind <= 0.0f) return;
		Gain = GetLossGain(Behind, KnockedOutPlayer->mPctRaceComplete, -0.3f, -0.1f);
	}
	else return;

	float OldBonus = AdaptiveBonus;
	RaceStatus->mCaluclatedAdaptiveGain = true;
	SetAdaptiveBonus(min(max(OldBonus + Gain, -1.0f), 1.0f));
	DALManager_SetFloat((void*)_gTheDALManager, DAL_CAREER_6000, AdaptiveBonus, -1, -1, -1);
	DebugLog("AdaptiveDifficulty: %.3f -> %.3f (reason %d)", OldBonus, AdaptiveBonus, Reason);
}

// Port of PC 0x624F30
void __fastcall GRaceStatus_StopMasterTimer(GRaceStatus* RaceStatus)
{
	if (RaceStatus) GTimer_Stop(&RaceStatus->mRaceMasterTimer);
}

// The player finished or is out of the race, and it wasn't left yet
bool GRaceStatus_IsPlayersRaceOver()
{
	GRaceStatus* RaceStatus = GetRaceStatus();
	if (!RaceStatus || RaceStatus->mPlayMode != GRACESTATUS_PLAYMODE_RACING || !RaceStatus->mRaceParms) return false;

	for (int i = 0; i < RaceStatus->mRacerCount; i++)
	{
		GRacerInfo* Racer = &RaceStatus->mRacerInfo[i];
		if (GRacerInfo_GetIsHuman(Racer)) return Racer->mFinishedRacing || Racer->mKnockedOut || Racer->mDNF;
	}
	return false;
}

// Port of PC sub_651040: adds the spawned wingman to the race as a crew racer (or as a player racer without a crew member)
void GRaceStatus_AddWingmanRacer(void* WingmanVehicle, GCrewMember* CrewMember)
{
	if (!WingmanVehicle) return;

	ISimable* Simable = VCall<ISimable*>(WingmanVehicle, 1); // GetSimable
	if (!Simable) return;

	GRaceStatus* RaceStatus = GetRaceStatus();
	GRacerInfo* RacerInfo;

	if (CrewMember)
	{
		// Port of PC sub_6250D0 (GRaceStatus::AddSimable for crew members), dropped from the arcade build
		RacerInfo = &RaceStatus->mRacerInfo[RaceStatus->mRacerCount++];
		GRacerInfo_ClearAll(RacerInfo);

		RacerInfo->mhSimable = Simable->mHandle;
		RacerInfo->mIndex = RaceStatus->mRacerCount - 1;

		if (Simable->IsPlayer())
		{
			RacerInfo->mCrewIndex = 0;
			RacerInfo->mCrewMember = nullptr;
			RacerInfo->mCrewMemberRole = RacerInfo->mIndex == 0;
		}
		else
		{
			RacerInfo->mGameCharacter = nullptr;
			GRacerInfo_SetCrewMemberInfo(RacerInfo, CrewMember, 0); // Team from the crew list, skill and name from the crew member
		}
	}
	else RacerInfo = GRaceStatus_AddSimablePlayer(RaceStatus, Simable);

	IPerpetrator* Perpetrator = (IPerpetrator*)Simable->Find(IPerpetrator_IHandle);
	if (Perpetrator) Perpetrator->SetRacerInfo(RacerInfo);

	IPlayer* Player = Simable->GetPlayer();
	if (Player)
	{
		void* PlayerSettings = Player->Find(IPlayer_IHandle);
		if (PlayerSettings)
		{
			BYTE* Settings = VCall<BYTE*>(PlayerSettings, 2);
			GRacerInfo_SetName(RacerInfo, (const char*)(Settings + 5117)); // PC: + 5109
		}
	}
}

// 0x608CA4 (Game.StartRace, GRaceStatus::SetRacing)
// GVR's IsPlayerFinished flag is set when the player finishes and never cleared, the cabinet quits after a race.
// While it's set, AIVehicleHuman::FetchInput holds the brake and handbrake, and turns off nitrous and the auto reset, so the car barely moves in the next race or in free roam.
// Clear it when a race starts, and when free roam starts (SetRoaming_ELoadingScreenOff_Hook).
void __fastcall GRaceStatus_SetRacing_Hook(GRaceStatus* RaceStatus, void*)
{
	if (ReleaseBrakesAfterRace) *(bool*)_GVRPlayerFinished = false;
	hb_GRaceStatus_SetRacing.fun(RaceStatus);
	if (DebugLogEnabled) DebugLog_RaceStart(); // TEMPORARY
}


// PC 0x6125E0
int GRaceStatus_GetSideRouteShortcutNumber(GRaceStatus* RaceStatus, short SideRoute)
{
	if (SideRoute == -1) return GRACESTATUS_NO_SHORTCUT;
	for (int i = 0; i < GRACESTATUS_NUM_SHORTCUTS; i++)
		if (RaceStatus->mSideRoutes[i] == SideRoute) return i;
	return GRACESTATUS_NO_SHORTCUT;
}

// 0x424453 (AIPerpVehicle::Update): [Race] NoCatchUp. A racer off the road network still gets the game's full catch up, so it can find its way back.
bool __fastcall GRaceStatus_ComputeCatchUpSkill_Hook(GRaceStatus* RaceStatus, void*, GRacerInfo* RacerInfo, void* Pid, float* Output, float* Skill, bool OffWorld)
{
	if (!OffWorld) return false;
	return GRaceStatus_ComputeCatchUpSkill(RaceStatus, RacerInfo, Pid, Output, Skill, OffWorld);
}

// 0x406458 (AIPerpVehicle::ComputeSkill): [Race] NoCatchUp, the race's catch up is off
bool __fastcall GRaceParameters_GetCatchUp_NoCatchUp(void* /*RaceParameters*/)
{
	return false;
}
