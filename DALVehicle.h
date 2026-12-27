#pragma once

#include "InGameFunctions.h"

bool __stdcall DALVehicle_GetIsSpeedBreakerEnabled(int* Value, int /*PlayerNum*/);
void DALVehicle_GetInt_SpeedBreakerCodeCave();

// GVR removed DAL 2008 (speedbreaker charge) from DALVehicle::GetFloat (0x4A27B0), so the meter never filled and StartNewMode ran NO_SPEED.
// DALVehicle_GetFloat_Hook answers it like PC's DALVehicle::GetSpeedBreaker (0x4B6870): 0 in drift and touge races (GetIsSpeedBreakerEnabled 0x4A9E40).
#define DALVEHICLE_VTABLE_GETFLOAT ADDR(0x8B0DD0) // DALVehicle vtable, GetFloat(ValueID, float*, Arg1, Arg2, Arg3)
inline injector::hook_back<bool(__thiscall*)(void* DAL, int ValueID, float* Value, int Arg1, int Arg2, int Arg3)> hb_DALVehicle_GetFloat;
bool __fastcall DALVehicle_GetFloat_Hook(void* DAL, void*, int ValueID, float* Value, int Arg1, int Arg2, int Arg3);
