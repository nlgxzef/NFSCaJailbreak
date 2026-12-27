#pragma once

#include "Defines.h"
#include "GRaceDatabase.h"
#include "GRaceParameters.h"

inline void(__cdecl* RaceStarter_SetPlayerCar)(DWORD* RideInfo) = (void(__cdecl*)(DWORD*))ADDR(0x706050); // Player car from the startup race (preset ride or car type)

inline void(__cdecl* RaceStarter_StartRace)(Hash EventHash, int EntryPoint) = (void(__cdecl*)(Hash, int))ADDR(0x7477D0);

inline injector::hook_back<decltype(RaceStarter_SetPlayerCar)> hb_RaceStarter_SetPlayerCar;

void __cdecl RaceStarter_SetPlayerCar_Hook(DWORD* RideInfo);

inline injector::hook_back<decltype(GRaceDatabase_SetStartupRace)> hb_RaceStarter_SetStartupRace;
void __fastcall RaceStarter_SetStartupRace_Hook(void* RaceDatabase, void*, GRaceParameters* CustomRace, int Context);
