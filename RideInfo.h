#pragma once

#include "Defines.h"
#include "PresetCar.h"

#define RIDEINFO_CARTYPE 0
#define RIDEINFO_CUSTOMIZATION 2 // FECustomizationRecord*
#define RIDEINFO_RECORD 4 // FECustomizationRecord

inline void(__thiscall* RideInfo_Init)(void* Ride, Hash CarType, int Usage, int Arg3, int Arg4, int Arg5) = (void(__thiscall*)(void*, Hash, int, int, int, int))ADDR(0x764ED0);
inline void(__thiscall* RideInfo_FillWithPreset)(void* Ride, PresetCar* Preset) = (void(__thiscall*)(void*, PresetCar*))ADDR(0x765860);
