#pragma once

#include "Defines.h"
#include "PresetCar.h"

struct FECustomizationRecord
{
	BYTE Unknown0[0xB8]; // Part and vinyl record indices, physics upgrades and tunings
	BYTE Handle; // -1 = free
	BYTE Unknown1[0x470 - 0xB9]; // Type, paints, autosculpt
};

inline void(__thiscall* FECustomizationRecord_Default)(FECustomizationRecord* Customization) = (void(__thiscall*)(FECustomizationRecord*))ADDR(0x49A620);

// Player car (PS3: RideInfo): car type, flags, customization record pointer, then the record itself (RaceStarter, sub_706050)
#define FECUSTOMIZATIONRECORD_SIZE 0x42C

inline void(__thiscall* FECustomizationRecord_Construct)(void* Record) = (void(__thiscall*)(void*))ADDR(0x40A4D0);
inline void(__thiscall* FECustomizationRecord_FillWithPreset)(void* Record, PresetCar* Preset) = (void(__thiscall*)(void*, PresetCar*))ADDR(0x76C910); // FillWithPresetAndReadFrom

#define FECUSTOMIZATIONRECORD_PHYSICS 4 // Physics::Upgrades::Package: 7 upgrade types, 8 bytes each
#define FECUSTOMIZATIONRECORD_PHYSICS_SIZE 56
#define FECUSTOMIZATIONRECORD_CARTYPE 188

#define FECUSTOMIZATIONRECORD_WRITETOGAME_CALLS { ADDR(0x42120D), ADDR(0x66840C), ADDR(0x70807E), ADDR(0x7081A0) } // Race start, wingman: record to VehicleCustomizations

inline void(__thiscall* FECustomizationRecord_WriteToGame)(FECustomizationRecord* Record, Hash VehicleKey, void* Customizations) = (void(__thiscall*)(FECustomizationRecord*, Hash, void*))ADDR(0x4914D0);

inline void(__thiscall* FECustomizationRecord_ConstructInStable)(FECustomizationRecord* Record) = (void(__thiscall*)(FECustomizationRecord*))ADDR(0x4A31D0);

void __fastcall FECustomizationRecord_WriteToGame_Hook(FECustomizationRecord* Record, void*, Hash VehicleKey, void* Customizations);
static_assert(sizeof(FECustomizationRecord) == 0x470);
