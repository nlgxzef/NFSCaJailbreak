#pragma once

#include "Defines.h"
#include "HudElement.h"
#include "IPlayer.h"

struct Tachometer : HudElement
{
	BYTE Unknown28[0xD4];
	bool mRpmsInitialized; // Tachometer::InitializeRpms (0x577CF0) sets the RPM dial up for the car's max RPM and redline once
};

static_assert(offsetof(Tachometer, mRpmsInitialized) == 252);

// PC's Tachometer (HUD_SingleRace.fng) has the speed as SPEED_DIGIT_1-3 text, the gear letter in GEAR_GROUP and HUD_SHIFT_ICON_NORMAL.
// GVR's Tachometer uses its own digit and gear images instead. After GVR's update, do PC's (Tachometer::Update, PC 0x5DA340) for them.
#define TACHOMETER_VTABLE_UPDATE ADDR(0x8C38B8) // Tachometer vtable 0x8C38B4, slot 1: Update(IPlayer*)

#define TACHOMETER_SHIFT_UP_RPM_BELOW_REDLINE 600.0f // Tweak_RPMBelowRedLineOfManualShiftUp

// GVR's Tachometer::Update shows GVR's gear display (HUD_GEAR_SELECTED, HUD_1-6GEAR_SELECTED) only when the cabinet's shifter setting
// (the -race transmission string, atoi) says manual, and only when the gear changes (last shown gear in 0x9D3214, kept from the last race).
#define TACHOMETER_UPDATE_TRANSMISSION_ATOI_1 ADDR(0x57E6DA) // call ds:atoi, 6 bytes: automatic hides the gear and RPM groups (AUTOMATIC scripts)
#define TACHOMETER_UPDATE_TRANSMISSION_ATOI_2 ADDR(0x57ECE6) // Over-revving warning
#define TACHOMETER_UPDATE_TRANSMISSION_ATOI_3 ADDR(0x57EF96) // Manual/automatic speed backing
#define _Tachometer_LastShownGear ADDR(0x9D3214)
int __cdecl Tachometer_GetTransmission(const char* CabinetSetting);
int __cdecl Tachometer_GetManualLook(const char* CabinetSetting); // GVRManualTachometer: manual for the gauges (calls 1 and 3), the over-revving warning (call 2) keeps the real setting

inline void(__thiscall* Tachometer_Update)(void* Tachometer, void* Player) = (void(__thiscall*)(void*, void*))ADDR(0x57E350);
inline injector::hook_back<decltype(Tachometer_Update)> hb_Tachometer_Update;
void __fastcall Tachometer_Update_Hook(void* Tachometer, void*, void* Player);

// GVR's Tachometer::Update prints "km/h" from the code instead of the language file's string (PC 0x5DA340): the same push + call as MPH's
#define TACHOMETER_UPDATE_KMH ADDR(0x57E49A) // mov ebp, offset "km/h"; jmp, 7 bytes; GetLocalizedString's call is at 0x57E4A6

// Tachometer::InitializeRpms (0x577CF0, PC 0x5D3910) gives TEMP_RPM_NUMBERS (+0x30) the texture "HUD_RPM_%d" for the car's max RPM: 10000 above 8000, else 8000.
// The PC HUD has its own RPM textures, named HUD_RPM_8000_PC and HUD_RPM_10000_PC so they don't take the place of GVR's.
#define TACHOMETER_INITIALIZERPMS_FEHASHUPPER ADDR(0x577DE0) // call FEHashUpper("HUD_RPM_8000" or "HUD_RPM_10000")
Hash __cdecl Tachometer_InitializeRpms_FEHashUpper_Hook(const char* String);

void __fastcall Tachometer_WatchCar_Hook(Tachometer* Element, void*, IPlayer* Player);
