#include "stdafx.h"
#include "PCFNGs.h"
#include "InGameFunctions.h"
#include "Settings.h"
#include "DebugLog.h"
#include "UserProfile.h"
#include "ArcadeCareer.h"
#include "CustomStrings.h"
#include "Interfaces.h"
#include "ScreenPrintf.h"
#include "GlobalVariables.h"
#include "DALManager.h"
#include "RaceInformation.h"

// 0x588DB0 (RaceInformation::Update)
void __fastcall RaceInformation_SetTimeColor_Hook(FEObject* Object, void*, const int* Color, bool Relative)
{
	if (!PCFNGs_IsPCHUD()) hb_RaceInformation_SetTimeColor.fun(Object, Color, Relative);
}

// 0x8C3B68 (RaceInformation vtable, Update): PS3's lap / percent header on the PC HUD (RaceInformation::Update, PS3 0x2E9A98)
void __fastcall RaceInformation_Update_Hook(void* RaceInformation, void*, void* Player)
{
	hb_RaceInformation_Update.fun(RaceInformation, Player);
	if (!Player) return;

	const char* PackageName = *(const char**)((BYTE*)RaceInformation + HUDELEMENT_PACKAGENAME);
	if (!PackageName || !PCFNGs_IsPCPackage((FEPackage*)FEngFindPackage(PackageName))) return;

	// [HUD] PCHUDTimeLeft: GVR's time left in Arcade Career races (GVR's timer) instead of the time elapsed
	if (PCHUDTimeLeft && ArcadeCareer::UsesGVRTimer() && !*(bool*)_GVRPlayerFinished)
	{
		float Left = ArcadeCareer::GetGVRTimeLeft();
		int Ticks = (int)(Left * 4000.0f + 0.5f); // Timer: 4000 ticks a second
		char Value[16];
		Timer_PrintToHUDString(&Ticks, Value, 4);
		FEngPrintf(PackageName, FEOBJECT_RACEINFO_TIME, "%s", Value);
	}

	void* DAL = (void*)_gTheDALManager;
	int Type = 0, Pursuit = 0, NumLaps = 0;
	DALManager_GetInt(DAL, DAL_EVENT_TYPE, &Type, -1, -1, -1);
	DALManager_GetInt(DAL, DAL_PURSUIT_EXISTS, &Pursuit, -1, -1, -1);
	if ((Pursuit && !Type) || Type == 10 || (Pursuit && Type == 13)) return; // Pursuit timers: no header (PS3)
	int PlayerIndex = VCall<int>(Player, 7); // IPlayer::GetSettingIndex, as GVR's update calls it

	DALManager_GetInt(DAL, DAL_EVENT_NUM_LAPS, &NumLaps, -1, -1, -1);
	if (Type == 7) NumLaps++;

	FEObject* Header = (FEObject*)FEngFindObject(PackageName, FEOBJECT_RACEINFO_HEADER);
	if (Header) FEObject_SetVisibility(Header, true); // GVR hides it
	if (NumLaps <= 1)
	{
		float Pct = 0.0f;
		DALManager_GetFloat(DAL, DAL_RACER_PERCENT_COMPLETED, &Pct, PlayerIndex, -1, -1);
		if (Pct > 99.0f) Pct = floorf(Pct); // 99.6 doesn't round to 100 before the finish
		char Number[16];
		sprintf_s(Number, "%0.0f", Pct);
		FEngPrintf(PackageName, FEOBJECT_RACEINFO_HEADER, "%s", GetLocalizedString_Hook(LANGHASH_RACEINFO_COMPLETED));
		FEngPrintf(PackageName, FEOBJECT_RACEINFO_TOTAL, GetLocalizedString_Hook(LANGHASH_RACEINFO_PERCENT), Number);
		for (Hash Hidden : { FEOBJECT_RACEINFO_LAP, FEOBJECT_RACEINFO_DIVIDER })
		{
			FEObject* Object = (FEObject*)FEngFindObject(PackageName, Hidden);
			if (Object) FEObject_SetScript(Object, FESCRIPT_HIDE, true); // Percent: no lap number and divider
		}
	}
	else
	{
		int Lap = 0;
		DALManager_GetInt(DAL, DAL_RACER_CURR_LAP_NUM, &Lap, PlayerIndex, -1, -1);
		FEngPrintf(PackageName, FEOBJECT_RACEINFO_LAP, "%d", Lap);
		FEngPrintf(PackageName, FEOBJECT_RACEINFO_TOTAL, "%d", NumLaps);
		Hash HeaderString = Type == 7 ? LANGHASH_RACEINFO_TYPE7 : Type == 8 ? LANGHASH_RACEINFO_TYPE8 : LANGHASH_RACEINFO_LAP;
		FEngPrintf(PackageName, FEOBJECT_RACEINFO_HEADER, "%s", GetLocalizedString_Hook(HeaderString));
	}
}
