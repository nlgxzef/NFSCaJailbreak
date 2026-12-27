#pragma once

#include "InGameFunctions.h"
#include "Defines.h"

const char* GetSaveFolderName_Hook(Hash);

#define _PCMemcardManager_CheckLoadedData_VTableSlot ADDR(0x8E8248) // PCMemcardManager vtable (0x8E8230) + 0x18: the game's check of loaded data (0x6C9FA0), called by _ProcessLoad, nonzero = bad

inline int(__thiscall* PCMemcardManager_CheckLoadedData)(void* Manager, BYTE* Data) = (int(__thiscall*)(void*, BYTE*))ADDR(0x6C9FA0); // Profiles: build tag, then MD5 of the data (MemcardManager 0x52C060)
int __fastcall PCMemcardManager_CheckLoadedData_Hook(void* Manager, void*, BYTE* Data);
