#pragma once

inline bool(__thiscall* DALEvent_GetInt)(void* DAL, int ValueID, int* Value, int Arg1, int Arg2, int Arg3) = (bool(__thiscall*)(void*, int, int*, int, int, int))ADDR(0x492D40);
inline bool(__thiscall* DALEvent_GetFloat)(void* DAL, int ValueID, float* Value, int Arg1, int Arg2, int Arg3) = (bool(__thiscall*)(void*, int, float*, int, int, int))ADDR(0x489E10);

inline injector::hook_back<decltype(DALEvent_GetInt)> hb_DALEvent_GetInt;
bool __fastcall DALEvent_GetInt_Hook(void* DAL, void*, int ValueID, int* Value, int Arg1, int Arg2, int Arg3);
inline injector::hook_back<decltype(DALEvent_GetFloat)> hb_DALEvent_GetFloat;
bool __fastcall DALEvent_GetFloat_Hook(void* DAL, void*, int ValueID, float* Value, int Arg1, int Arg2, int Arg3);
