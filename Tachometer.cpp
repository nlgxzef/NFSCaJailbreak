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
#include "WatchCarHUD.h"
#include "CameraAI.h"
#include "DALManager.h"
#include "Tachometer.h"

// PC: Tachometer::GetLetterForGear
static const char* GetLetterForGear(int Gear)
{
	static const char* Gears[] = { "1", "2", "3", "4", "5", "6", "7", "8" };
	if (Gear >= 2 && Gear <= 9) return Gears[Gear - 2];
	return GetLocalizedString(Gear ? LANGHASH_HUD_TACH_ABBREV_NEUTRAL : LANGHASH_HUD_TACH_ABBREV_REVERSE);
}

// 0x8C38B8 (Tachometer vtable, Update)
// 0x57E6DA, 0x57ECE6, 0x57EF96 (Tachometer::Update, atoi of the cabinet's shifter setting): the player's Transmission option (1 = manual).
// With GVR's -race setting the profile has the cabinet's value already (0x486F04).
int __cdecl Tachometer_GetTransmission(const char*)
{
	UserProfile* Profile = GetUserProfile(0);
	return Profile ? Profile->mOptionsSettings.ThePlayerSettings[0].Transmission : 0;
}

// 0x57E6DA (AUTOMATIC scripts hide the gear, RPM meter, redline and their backing), 0x57EF96 (speed backing): the manual look with automatic too, like PC
int __cdecl Tachometer_GetManualLook(const char*)
{
	return 1;
}

// The Tachometer being updated belongs to the PC HUD: its RPM texture gets the _PC suffix
static bool UpdatingPCTachometer = false;

static bool IsPCTachometer(void* Tachometer)
{
	if (!PCFNGsEnabled || !Tachometer) return false;
	const char* PackageName = *(const char**)((BYTE*)Tachometer + HUDELEMENT_PACKAGENAME);
	return PackageName && PCFNGs_IsPCPackage((FEPackage*)FEngFindPackage(PackageName));
}

// 0x577DE0 (Tachometer::InitializeRpms, call FEHashUpper): HUD_RPM_8000_PC and HUD_RPM_10000_PC on the PC HUD
Hash __cdecl Tachometer_InitializeRpms_FEHashUpper_Hook(const char* String)
{
	if (!UpdatingPCTachometer) return FEHashUpper(String);
	char Name[32];
	sprintf_s(Name, "%s_PC", String);
	return FEHashUpper(Name);
}

void __fastcall Tachometer_Update_Hook(void* Tachometer, void*, void* Player)
{
	// A new HUD: show GVR's gear display for the current gear even if the last race ended in it
	static void* LastTachometer = nullptr;
	if (GVRGearDisplay && Tachometer != LastTachometer) *(int*)_Tachometer_LastShownGear = 0;
	LastTachometer = Tachometer;

	bool WasPCTachometer = UpdatingPCTachometer;
	UpdatingPCTachometer = IsPCTachometer(Tachometer);
	hb_Tachometer_Update.fun(Tachometer, Player);
	UpdatingPCTachometer = WasPCTachometer;
	if (!PCFNGsEnabled) return;

	const char* PackageName = *(const char**)((BYTE*)Tachometer + HUDELEMENT_PACKAGENAME);
	if (!Player || !PackageName || !PCFNGs_IsPCPackage((FEPackage*)FEngFindPackage(PackageName))) return;

	FEObject* Digits[3]; // Ones, tens, hundreds
	for (int i = 0; i < 3; i++) Digits[i] = (FEObject*)FEngFindObject(PackageName, bStringHashf("SPEED_DIGIT_%d", i + 1));
	FEObject* Gear = (FEObject*)FEngFindObject(PackageName, bStringHash("GEAR_GROUP"));
	FEObject* ShiftIcon = (FEObject*)FEngFindObject(PackageName, bStringHash("HUD_SHIFT_ICON_NORMAL"));

	int Index = (*(int(__thiscall**)(void*))(*(DWORD*)Player + IPLAYER_VTABLE_GETSETTINGSINDEX * 4))(Player);
	float Speed = 0.0f, Rpm = 0.0f, Redline = 0.0f;
	int GearID = 1, ShiftPotential = 0, PerfectLaunch = 0;
	DALManager_GetFloat((void*)_gTheDALManager, DAL_VEHICLE_SPEED_LOCALIZED, &Speed, Index, -1, -1);
	DALManager_GetFloat((void*)_gTheDALManager, DAL_VEHICLE_RPM, &Rpm, Index, -1, -1);
	DALManager_GetFloat((void*)_gTheDALManager, DAL_VEHICLE_RED_LINE, &Redline, Index, -1, -1);
	DALManager_GetInt((void*)_gTheDALManager, DAL_VEHICLE_GEAR, &GearID, Index, -1, -1);
	DALManager_GetInt((void*)_gTheDALManager, DAL_VEHICLE_SHIFT_POTENTIAL, &ShiftPotential, Index, -1, -1);
	DALManager_GetInt((void*)_gTheDALManager, DAL_VEHICLE_IN_PERFECT_LAUNCH_RANGE, &PerfectLaunch, Index, -1, -1);

	// Speed digits
	Speed = fabsf(Speed);
	int Hundreds = (int)(Speed * 0.01f);
	float Rest = Speed - Hundreds * 100.0f;
	int Tens = (int)(Rest * 0.1f);
	int Ones = (int)(Rest - Tens * 10.0f);
	if (Digits[2]) FEPrintfObject(Digits[2], "%d", Hundreds);
	if (Digits[1]) FEPrintfObject(Digits[1], "%d", Tens);
	if (Digits[0]) FEPrintfObject(Digits[0], "%d", Ones);
	FEObject_SetVisibility(Digits[2], Hundreds > 0);
	FEObject_SetVisibility(Digits[1], Hundreds > 0 || Tens > 0);
	FEObject_SetVisibility(Digits[0], true);

	// Gear letter
	if (Gear) FEPrintfObject(Gear, "%s", GetLetterForGear(GearID));

	// Shift light
	if (ShiftIcon)
	{
		Hash Script = Rpm >= Redline ? FESCRIPT_SHIFT_BLINK : (ShiftPotential >= 2 || PerfectLaunch) ? FESCRIPT_SHIFT_ON : FESCRIPT_SHIFT_OFF;
		if (!FEObject_IsScriptSet(ShiftIcon, Script)) FEObject_SetScript(ShiftIcon, Script, true);
	}
}

void __fastcall Tachometer_WatchCar_Hook(Tachometer* Element, void*, IPlayer* Player)
{
	WatchedCarScope Scope(Player, false);

	static ISimable* LastSimable = nullptr;
	if (HUDSimable != LastSimable) Element->mRpmsInitialized = false; // Another car's dial
	LastSimable = HUDSimable;

	bool WasPCTachometer = UpdatingPCTachometer;
	UpdatingPCTachometer = IsPCTachometer(Element);
	Tachometer_Update_Original(Element, Player);
	UpdatingPCTachometer = WasPCTachometer;
}
