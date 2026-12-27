#pragma once

#define _FEPackageManager_mInstance ADDR(0xA0B39C) // FEPackageManager*; its package data list (head) at +4
#define FEPACKAGEMANAGER_SCREENLIST 4

inline void*(__thiscall* FEPackageManager_FindPackage)(void* PackageManager, const char* PackageName) = (void*(__thiscall*)(void*, const char*))ADDR(0x5302B0); // FEPackageData* (0x5858D0)
