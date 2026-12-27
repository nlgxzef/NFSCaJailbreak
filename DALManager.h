#pragma once

// DALManager
inline bool(__thiscall* DALManager_GetInt)(void* DALManager, int ValueID, int* Value, int Arg1, int Arg2, int Arg3) = (bool(__thiscall*)(void*, int, int*, int, int, int))ADDR(0x479300);
inline bool(__thiscall* DALManager_GetFloat)(void* DALManager, int ValueID, float* Value, int Arg1, int Arg2, int Arg3) = (bool(__thiscall*)(void*, int, float*, int, int, int))ADDR(0x4791A0);
inline bool(__thiscall* DALManager_SetFloat)(void* DALManager, int ValueID, float Value, int Arg1, int Arg2, int Arg3) = (bool(__thiscall*)(void*, int, float, int, int, int))ADDR(0x4791F0);
inline bool(__thiscall* DALManager_SetInt)(void* DALManager, int ValueID, int Value, int Arg1, int Arg2, int Arg3) = (bool(__thiscall*)(void*, int, int, int, int, int))ADDR(0x479350); // vtable +0x1C (0x4793C0 is IncrementInt)
inline bool(__thiscall* DALManager_GetString)(void* DALManager, int ValueID, char* Buffer, int BufferSize, int Arg1, int Arg2, int Arg3) = (bool(__thiscall*)(void*, int, char*, int, int, int, int))ADDR(0x479460);
