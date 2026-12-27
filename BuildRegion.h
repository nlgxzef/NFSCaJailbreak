#pragma once

#include "Languages.h"

inline bool(__cdecl* BuildRegion_IsAmerica)() = (bool(__cdecl*)())ADDR(0x63FC90);

bool __cdecl BuildRegion_ShowLanguageSelect_Hook();
bool __cdecl BuildRegion_IsLanguageAvailable_Hook(int Language);
