#pragma once

#include "Defines.h"

struct FECarRecord
{
	unsigned int Handle; // -1 = free
	Hash FEKey; // frontend collection
	Hash VehicleKey; // pvehicle collection
	unsigned int FilterBits;
	BYTE Customization; // -1 = none
	BYTE CareerHandle; // -1 = none
	WORD Padd;
	BYTE GVRUnknown[32]; // GVR added 32 bytes (PC: 0x14 bytes)
};

#define FECARRECORD_HANDLE_QUICKRACE_DEFAULT 0x12345678

inline void(__thiscall* FECarRecord_Default)(FECarRecord* CarRecord) = (void(__thiscall*)(FECarRecord*))ADDR(0x4855C0);

inline Hash(__thiscall* FECarRecord_GetType)(FECarRecord* CarRecord) = (Hash(__thiscall*)(FECarRecord*))ADDR(0x4856A0);
inline Hash(__thiscall* FECarRecord_GetNameHash)(FECarRecord* CarRecord) = (Hash(__thiscall*)(FECarRecord*))ADDR(0x49A400);
inline int(__thiscall* FECarRecord_GetCost)(FECarRecord* CarRecord) = (int(__thiscall*)(FECarRecord*))ADDR(0x4910D0);

inline bool(__stdcall* FECarRecord_IsStockPhysics)(FECarRecord* CarRecord) = (bool(__stdcall*)(FECarRecord*))ADDR(0x48C5E0);

bool __stdcall FECarRecord_IsStockPhysics_Hook(FECarRecord* CarRecord);
static_assert(sizeof(FECarRecord) == 52);
