#pragma once

#include "Defines.h"
#include "GRaceParameters.h"

inline GRaceParameters*(__thiscall* GRaceDatabase_GetRaceFromHash)(void* RaceDatabase, Hash EventHash) = (GRaceParameters*(__thiscall*)(void*, Hash))ADDR(0x5D76D0);

inline void(__thiscall* GRaceDatabase_SetStartupRace)(void* RaceDatabase, GRaceParameters* CustomRace, int Context) = (void(__thiscall*)(void*, GRaceParameters*, int))ADDR(0x5FB680);

#define GRACEDATABASE_GETDRIFTSCORING ADDR(0x432FF0) // thiscall, GRaceDatabase+0x44

inline GRaceParameters*(__thiscall* GRaceDatabase_GetRaceFromKey)(void* RaceDatabase, Hash Key) = (GRaceParameters*(__thiscall*)(void*, Hash))ADDR(0x5D7760);

// GRaceDatabase
inline BYTE*(__thiscall* GRaceDatabase_GetStartupRace)(void* RaceDatabase) = (BYTE*(__thiscall*)(void*))ADDR(0x716020);
