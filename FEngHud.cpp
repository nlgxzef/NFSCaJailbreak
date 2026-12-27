#include "stdafx.h"
#include "DALIDs.h"
#include "FEngHud.h"
#include "DebugLog.h"
#include "Settings.h"
#include "VideoSettings.h"
#include "WidescreenHUD.h"
#include "PCFNGs.h"
#include "ArcadeCareer.h"
#include "GlobalVariables.h"
#include "CameraMover.h"
#include "eViewPlatInfo.h"
#include "IPlayer.h"
#include "DALManager.h"
#include "GenericMessage.h"
#include "SndCamera.h"
#include "SplitTime.h"
#include "Sim.h"
#include "TimeExtension.h"

// PC (FEngHud::DetermineHudFeatures 0x5DC4B0, arcade 0x580AE0): GVR removed the crew meter (0x200000, WingmanMeter) and split time (0x10) features.
// The rest matches PC, plus two GVR returns without the normal HUD bit 0x10000000 (0 when racing with 0xB483B2 set, 8 with 0xA1F0E8 set), which this leaves as they are.
// Features are 64 bit: the high word is 1 (FeFadeToBlack, FEngHud slot 202) on a normal HUD.
unsigned __int64 __fastcall FEngHud_DetermineHudFeatures_Hook(FEngHud* Hud, void*, void* Player)
{
	unsigned __int64 Features = hb_FEngHud_DetermineHudFeatures.fun(Hud, Player);

	if (DebugLogEnabled) DebugLog_Hud(Hud, (unsigned int)Features); // TEMPORARY
	if (!(Features & 0x10000000)) return Features; // Not a normal HUD (hidden, NIS or GVR special cases)

	// [HUD] PCHUDHurryTimer: the HURRY flasher (TimeExtension, 0x2000000) in Arcade Career races on GVR's timer, as in races with a time limit
	if (PCHUDHurryTimer && ArcadeCareer::UsesGVRTimer())
	{
		FEPackage* Package = (FEPackage*)FEngFindPackage("HUD_SingleRace.fng");
		if (Package && PCFNGs_IsPCPackage(Package)) Features |= 0x2000000;
	}

	if (!CrewMeterAndSplitTimes) return Features;

	int PlayerIndex = Hud->PlayerNumber;

	int IsCrewInfoOn = 0, IsCrewMeterVisible = 0;
	DALManager_GetInt((void*)_gTheDALManager, DAL_OPTIONS_CREW_INFO_ON, &IsCrewInfoOn, PlayerIndex, -1, -1);
	if (IsCrewInfoOn && DALManager_GetInt((void*)_gTheDALManager, DAL_CREWMEMBER_CURR_CREW_IS_METER_VISIBLE, &IsCrewMeterVisible, -1, -1, -1) && IsCrewMeterVisible)
		Features |= 0x200000;

	int EventType = 0;
	if (DALManager_GetInt((void*)_gTheDALManager, DAL_EVENT_TYPE, &EventType, -1, -1, -1))
	{
		int SplitTimeType = 0;
		DALManager_GetInt((void*)_gTheDALManager, DAL_OPTIONS_SPLIT_TIME_TYPE, &SplitTimeType, PlayerIndex, -1, -1);
		int EventHash = 0; // PC masks the tutorials (1.cross 0x99C27E3B, 1.tutor 0x72743299) with 0xFBFFFFE7 after this, which takes split times off again
		bool Tutorial = DALManager_GetInt((void*)_gTheDALManager, DAL_EVENT_HASH, &EventHash, -1, -1, -1) && ((unsigned int)EventHash == 0x99C27E3B || EventHash == 0x72743299);
		if (EventType != 7 && EventType != 9 && EventType != 5 && EventType != 6 && EventType != 8 && SplitTimeType && !Tutorial)
			Features |= 0x10;

		static int LoggedEventType = -1, LoggedSplitTimeType = -1; // TEMPORARY: why the split times don't flash
		if (DebugLogEnabled && (EventType != LoggedEventType || SplitTimeType != LoggedSplitTimeType))
		{
			LoggedEventType = EventType;
			LoggedSplitTimeType = SplitTimeType;
			DebugLog("SplitTime: event type %d, split time type %d, features %08X %08X", EventType, SplitTimeType, (unsigned int)(Features >> 32), (unsigned int)Features);
		}
	}

	return Features;
}

void __fastcall FEngHud_SetHudFeatures_Hook(FEngHud* Hud, void*, unsigned __int64 Features)
{
	unsigned __int64 Changed = Hud->CurrentHudFeatures ^ Features;
	FEngHud_SetHudFeatures(Hud, Features);
	if (!(Changed & 0x10) || Hud->PlayerNumber < 0 || Hud->PlayerNumber > 1) return;
	if (HudElement* Element = ((HudElement**)SPLITTIME_ELEMENTS)[Hud->PlayerNumber]) HudElement_Toggle(Element, Features);
}

static void __cdecl GvrCheckpointAward(int Seconds)
{
	if (Seconds <= 0 || !ArcadeCareer::UsesGVRTimer() || !*(int*)_IPlayer_Count) return;
	FEPackage* Hud = (FEPackage*)FEngFindPackage("HUD_SingleRace.fng");
	if (!Hud || !PCFNGs_IsPCPackage(Hud)) return; // GVR's HUD has its own
	TimeExtension_RequestTimeExtensionMessage(**(IPlayer***)_IPlayer_ListStart, (float)Seconds); // The player, as RequestTimeExtensionMessage's own flashers take it
}

__declspec(naked) void GvrCheckpointAward_Stub()
{
	__asm
	{
		push eax // The award
		call GvrCheckpointAward
		add esp, 4
		mov eax, GVR_PLAYSOUND // Then the call it replaces, with its argument and return address
		jmp eax
	}
}

// Port of PC SplitTime::Update (0x5DBBB0): a flasher with each split time (or drift split score) and each lap time
// 0x8C3624 (GenericMessage vtable, Update): the NEXT CHECKPOINT flasher counts down instead of keeping the time it appeared with
// CrewMeterAndSplitTimes = 2, drift events on the PC HUD: EA never had a drift with a time limit. While TIME BONUS or NEXT CHECKPOINT is queued or showing,
// the flasher group (GENERICMESSAGEPRIMARY1) moves down off the SPEED BONUS meter (their icon overlaps it, drift's text-only messages don't),
// and drift's score and drift messages (no icon) wait: DriftScoring re-requests its looping score text every frame and FinalizeLastDrift's messages
// took NEXT CHECKPOINT's queued slot, so it never showed.
const Hash TimeBonusIcon = bStringHashConst("FLASHER_BONUS_TIME_ICON");
const Hash CheckpointIcon = bStringHashConst("FLASHER_CHECKPOINT_ICON");

bool IsTimeExtensionFlasher(const GenericMessageData& Message) { return Message.Icon == TimeBonusIcon || Message.Icon == CheckpointIcon; }

bool IsPCHudDriftEvent()
{
	if (CrewMeterAndSplitTimes != CREWMETER_LIVE_NEXT_CHECKPOINT) return false;
	int EventType = 0;
	DALManager_GetInt((void*)_gTheDALManager, DAL_EVENT_TYPE, &EventType, -1, -1, -1);
	if (EventType != 5 && EventType != 6) return false;
	return PCFNGs_IsPCHUD();
}

bool HasTimeExtensionFlasher(GenericMessage* Element)
{
	for (GenericMessageData& Message : Element->Primary) if (Message.State && IsTimeExtensionFlasher(Message)) return true;
	return false;
}


void __cdecl HUD_ShowTimeExtension_Log(float Seconds)
{
	DebugLog("HUD.ShowTimeExtension(%.2f)", Seconds);
	((void(__cdecl*)(float))HUD_SHOWTIMEEXTENSION)(Seconds);
}

// 0x588A3E (GVR HUD update, "Use NOS" hint GVR_NOS_READY(2)): GVR shows it after 40 seconds below 88 without using NOS, for cars without NOS too
bool HUD_NOSHint_IsRacing_Hook()
{
	if (NOSHint == NOSHINT_OFF || !hb_HUD_IsRacing.fun()) return false;
	if (NOSHint == NOSHINT_ALWAYS) return true;

	int HasNOS = 0; // Single player, player 0
	return DALManager_GetInt((void*)_gTheDALManager, DAL_VEHICLE_IS_REVOLUTION_WHEEL_VISIBLE, &HasNOS, 0, -1, -1) && HasNOS;
}

// 0x579DA0 (FEngHud::SetWideScreenMode, runs every HUD update)
// Same as PS3, with the widescreen scripts and the minimap move scaled for the aspect ratio (the game moves the minimap 120 units for 16:9).
float AppliedMinimapWidescreenMove;

float AppliedGVRWidescreenMove;

void MoveMinimap(Minimap* Map, float Amount)
{
	if (!Map) return;

	float X = Map->mTrackMapCentre.x += Amount;
	if (Map->mPlayerCarIndicator) Map->mPlayerCarIndicator->pData->Pos.x = X;
	if (Map->mPlayerCarPulse) Map->mPlayerCarPulse->pData->Pos.x = X;
}

char __fastcall FEngHud_SetWideScreenMode_Hook(FEngHud* Hud)
{
	if (DebugLogEnabled) // TEMPORARY: the sound mixer's camera state (SndCamera::m_CurCamState[0] 0xA01AC4: 0 default, 1 bumper, 2 in-car, 3 jump, 5 collision; bumper and in-car muffle outside sounds)
	{
		static int LastCamState = -1;
		int CamState = *(int*)SNDCAMERA_CURCAMSTATE;
		if (CamState != LastCamState) DebugLog("Sound camera state %d -> %d", LastCamState, CamState);
		LastCamState = CamState;
	}
	bool Widescreen = IsHUDWidescreen();
	if (Hud->mCurrentWidescreenSetting == Widescreen) return 0;
	Hud->mCurrentWidescreenSetting = Widescreen;

	const char* PackageName = Hud->pPackageName;
	Minimap* Map = Hud->pMinimap;

	FEPackage* Package = (FEPackage*)FEngFindPackage(PackageName);

	if (Widescreen)
	{
		ScaleWidescreenHUDPackage(Package, MSG_WIDESCREEN_MODEHUD);
		FEngQueuePackageMessage(*(void**)_FEngManager, MSG_WIDESCREEN_MODEHUD, PackageName, 0);

		AppliedGVRWidescreenMove = HUD_WIDESCREEN_MOVE * GetWidescreenHUDScale();
		AppliedMinimapWidescreenMove = AppliedGVRWidescreenMove;
		if (MoveGVRWidescreenHUDGroups(Package, AppliedGVRWidescreenMove)) AppliedMinimapWidescreenMove = 0.0f; // The minimap group moved the icons already
		MoveMinimap(Map, -AppliedMinimapWidescreenMove);
	}
	else
	{
		ScaleWidescreenHUDPackage(Package, MSG_NORMAL_MODEHUD);
		FEngQueuePackageMessage(*(void**)_FEngManager, MSG_NORMAL_MODEHUD, PackageName, 0);

		MoveGVRWidescreenHUDGroups(Package, -AppliedGVRWidescreenMove);
		MoveMinimap(Map, AppliedMinimapWidescreenMove);
		AppliedGVRWidescreenMove = 0.0f;
		AppliedMinimapWidescreenMove = 0.0f;
	}

	return 0;
}

// --- HUD shake ([HUD] HUDShake) ---

static float HUDShakeSize = 1.0f; // The last FEngHud::UpdateShake result, for Minimap::Update

// ApplyHudShake (PC 0x69AF60): how far the player's view is shaken
static float ApplyHudShake(int ViewID)
{
	if (Sim_GetSpeed() < 1.0f) return 0.0f;
	int PlayerIndex;
	if (ViewID == EVIEW_PLAYER1 || ViewID == EVIEW_PLAYER1_RVM) PlayerIndex = 0;
	else if (ViewID == EVIEW_PLAYER2) PlayerIndex = 1;
	else return 0.0f;

	float Shake[3];
	tShaker_GetShake((BYTE*)_CameraShakers + PlayerIndex * TSHAKER_SIZE, Shake);
	return sqrtf(Shake[0] * Shake[0] + Shake[1] * Shake[1] + Shake[2] * Shake[2]);
}

// FEngHud::UpdateShake (PC 0x5D53A0)
static float FEngHud_UpdateShake(FEngHud* Hud, IPlayer* Player)
{
	if (!Hud->pMainGroup) return 1.0f;

	float Intensity = 0.0f;
	Pip* PipElement = (Pip*)Hud->pPip;
	if (Player && !(PipElement && PipElement->mPipIsOnScreen))
	{
		int ViewID = Player->GetRenderPort();
		Intensity = ApplyHudShake(ViewID) * HUDSHAKE_SCALE;
		float Speed;
		if (Intensity == 0.0f && DALManager_GetFloat((void*)_gTheDALManager, DAL_VEHICLE_SPEED_MPS, &Speed, Player->GetSettingsIndex(), -1, -1) && Speed >= HUDSHAKE_NOISE_SPEED)
		{
			Camera* ViewCamera = *(Camera**)((BYTE*)_eViews + ViewID * EVIEW_SIZE + EVIEW_CAMERA);
			if (ViewCamera) Intensity = ViewCamera->NoiseIntensity * HUDSHAKE_NOISE_SCALE;
		}
	}

	float Size = Intensity + 1.0f;
	FEObject_SetSize(Hud->pMainGroup, Size, Size);
	return Size;
}

// 0x58D919 (FEngHud::Update, call FEngHud::SetWideScreenMode): PC calls UpdateShake after it while the HUD has features
char __fastcall HUDShake_SetWideScreenMode_Hook(FEngHud* Hud)
{
	char Result = hb_HUDShake_SetWideScreenMode.fun(Hud);
	if (Hud->CurrentHudFeatures) HUDShakeSize = FEngHud_UpdateShake(Hud, (IPlayer*)Hud->pPlayer);
	return Result;
}

// 0x58D952 (FEngHud::Update, call Minimap::Update): the shake size instead of GVR's 1.0, like PC
void __fastcall HUDShake_MinimapUpdate_Hook(Minimap* Map, void*, IPlayer* Player, float /*Scale*/, float DeltaTime)
{
	hb_HUDShake_MinimapUpdate.fun(Map, Player, HUDShakeSize, DeltaTime);
}
