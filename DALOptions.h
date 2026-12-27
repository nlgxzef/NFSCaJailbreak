#pragma once

#include "InGameFunctions.h"

inline bool(__thiscall* DALOptions_GetInt)(void* DALOptions, int ValueID, int* Value, int Arg1, int Arg2, int Arg3) = (bool(__thiscall*)(void*, int, int*, int, int, int))ADDR(0x4A8710);
inline bool(__thiscall* DALOptions_GetDefaultInt)(void* DALOptions, int ValueID, int* Value, int Arg1, int Arg2, int Arg3) = (bool(__thiscall*)(void*, int, int*, int, int, int))ADDR(0x493A70);
inline bool(__thiscall* DALOptions_SetInt)(void* DALOptions, int ValueID, int Value, int Arg1, int Arg2, int Arg3) = (bool(__thiscall*)(void*, int, int, int, int, int))ADDR(0x493360);
inline bool(__thiscall* DALOptions_IncrementInt)(void* DALOptions, int ValueID, int Amount, int Arg1, int Arg2, int Arg3) = (bool(__thiscall*)(void*, int, int, int, int, int))ADDR(0x4A4290);
inline bool(__thiscall* DALOptions_GetFloat)(void* DALOptions, int ValueID, float* Value, int Arg1, int Arg2, int Arg3) = (bool(__thiscall*)(void*, int, float*, int, int, int))ADDR(0x48ADD0);
inline bool(__thiscall* DALOptions_SetFloat)(void* DALOptions, int ValueID, float Value, int Arg1, int Arg2, int Arg3) = (bool(__thiscall*)(void*, int, float, int, int, int))ADDR(0x48AFD0);
inline bool(__thiscall* DALOptions_GetDefaultFloat)(void* DALOptions, int ValueID, float* Value, int Arg1, int Arg2, int Arg3) = (bool(__thiscall*)(void*, int, float*, int, int, int))ADDR(0x47C3C0);

void DALOptions_InstallIntHooks(); // For DAL_WINDOW_MODE, DAL_LANGUAGE and DAL_COMPOSED_MUSIC
inline injector::hook_back<decltype(DALOptions_GetInt)> hb_DALOptions_GetInt;
bool __fastcall DALOptions_GetInt_Hook(void* DALOptions, void*, int ID, int* Value, int Arg1, int Arg2, int Arg3);
inline injector::hook_back<decltype(DALOptions_GetDefaultInt)> hb_DALOptions_GetDefaultInt;
bool __fastcall DALOptions_GetDefaultInt_Hook(void* DALOptions, void*, int ID, int* Value, int Arg1, int Arg2, int Arg3);
inline injector::hook_back<bool(__thiscall*)(void* DALOptions, int Amount)> hb_IncScreenRes;
bool __stdcall IncScreenRes_Hook(int Amount);
inline injector::hook_back<decltype(DALOptions_SetInt)> hb_DALOptions_SetInt;
bool __fastcall DALOptions_SetInt_Hook(void* DALOptions, void*, int ID, int Value, int Arg1, int Arg2, int Arg3);
inline injector::hook_back<decltype(DALOptions_IncrementInt)> hb_DALOptions_IncrementInt;
bool __fastcall DALOptions_IncrementInt_Hook(void* DALOptions, void*, int ID, int Amount, int Arg1, int Arg2, int Arg3);
inline injector::hook_back<bool(__thiscall*)(void* DALOptions, int* Value)> hb_DALOptions_GetWidescreen;
bool __stdcall DALOptions_GetWidescreen_Hook(int* Value);
inline injector::hook_back<decltype(DALOptions_GetFloat)> hb_DALOptions_GetFloat;
bool __fastcall DALOptions_GetFloat_Hook(void* DALOptions, void*, int ID, float* Value, int Arg1, int Arg2, int Arg3);
inline injector::hook_back<decltype(DALOptions_SetFloat)> hb_DALOptions_SetFloat;
bool __fastcall DALOptions_SetFloat_Hook(void* DALOptions, void*, int ID, float Value, int Arg1, int Arg2, int Arg3);
inline injector::hook_back<decltype(DALOptions_GetDefaultFloat)> hb_DALOptions_GetDefaultFloat;
bool __fastcall DALOptions_GetDefaultFloat_Hook(void* DALOptions, void*, int ID, float* Value, int Arg1, int Arg2, int Arg3);

// 0x47D7E0 (1 reference)
inline const GameAddress DALOptions_IncScreenRes_Calls[] =
{
	0x4A4336,
};

// 0x47D060 (1 reference)
inline const GameAddress DALOptions_GetWidescreen_Calls[] =
{
	0x4A898B,
};

#define DALOPTIONS_GETDEFAULTINT_SPEEDUNITS ADDR(0x493AAA) // GetCurrentLanguage, the same for the default
