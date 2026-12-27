#pragma once

#include "Defines.h"
#include "GCareer.h"
#include "PresetCar.h"

struct GCrewMember : GCareerElement
{
};

inline PresetCar*(__thiscall* GCrewMember_GetPresetRide)(GCrewMember* CrewMember, Hash VehicleKey) = (PresetCar*(__thiscall*)(GCrewMember*, Hash))ADDR(0x5FCDD0); // PC: 0x646790
