#pragma once

// DALFeVehicle::GetInt (0x4AA850) getters that look the car up in the stable themselves
#define DALFEVEHICLE_GETNAMEHASH_CALL ADDR(0x4AA908) // DAL 7010
#define DALFEVEHICLE_GETCOST_CALL ADDR(0x4AA934) // DAL 7016
#define DALFEVEHICLE_GETCLASSVALUE_CALL ADDR(0x4AA998) // DAL 7017: the car's pvehicle value at layout +44
#define DALFEVEHICLE_ISSTOCKPHYSICS_CALL ADDR(0x4ABD0D) // 0x48C5E0 reads the car's customization record without a null check
inline bool(__stdcall* DALFeVehicle_GetNameHash)(int* Value, unsigned int Handle) = (bool(__stdcall*)(int*, unsigned int))ADDR(0x49B660);
inline bool(__stdcall* DALFeVehicle_GetCost)(int* Value, unsigned int Handle) = (bool(__stdcall*)(int*, unsigned int))ADDR(0x493220);
inline bool(__stdcall* DALFeVehicle_GetClassValue)(int* Value, unsigned int Handle) = (bool(__stdcall*)(int*, unsigned int))ADDR(0x48A7B0);

bool __stdcall DALFeVehicle_GetNameHash_Hook(int* Value, unsigned int Handle);
bool __stdcall DALFeVehicle_GetCost_Hook(int* Value, unsigned int Handle);
bool __stdcall DALFeVehicle_GetClassValue_Hook(int* Value, unsigned int Handle);

#define DALFEVEHICLE_ISCARUNLOCKED_CASE ADDR(0x4AA8B3) // DALFeVehicle::GetInt, DAL 7003: GVR's "*Value = 1; return true;", 17 bytes
enum : DWORD { DALFEVEHICLE_GETINT_RETURN = ADDR(0x4AA8AE) }; // pop edi, pop esi, retn 14h

bool __stdcall DALFeVehicle_GetIsCarUnlocked(int* Value, unsigned int Handle);
void DALFeVehicle_GetIsCarUnlockedCodeCave();
