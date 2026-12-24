#pragma once

#include "InGameFunctions.h"
#include "DALManager.h"

inline injector::hook_back<decltype(DALManager_SetInt)> hb_MainMenuStateManager_SetTimeInMenu;
bool __fastcall MainMenuStateManager_SetTimeInMenu_Hook(void* DALManager, void*, int ValueID, int Value, int Arg1, int Arg2, int Arg3);
inline injector::hook_back<decltype(IsOnline)> hb_MainMenuStateManager_IsOnline;
bool MainMenuStateManager_IsOnline_Hook();
