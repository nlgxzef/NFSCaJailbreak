#pragma once

#include "GRacerInfo.h"

inline GRacerInfo*(__stdcall* DALRacer_GetRacerInfo)(int Racer) = (GRacerInfo*(__stdcall*)(int))0x4A0920; // 0 = the player
