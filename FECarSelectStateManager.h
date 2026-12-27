#pragma once

#include "FEStateManager.h"

#define FECARSELECTSTATEMANAGER_SIZE 0xE8

inline FEStateManager*(__thiscall* FECarSelectStateManager_Construct)(void* Memory, FEStateManager* Parent, int Mode, int EventType) = (FEStateManager*(__thiscall*)(void*, FEStateManager*, int, int))ADDR(0x5C26D0);

// FECarSelectStateManager (PC: 0x8627C0 BuildCarList, 0x862030 HandlePadUp, 0x840F30 FeCarSelect::RefreshFilterInfo)
#define _FECarSelectStateManager_HandlePadUpSlot ADDR(0x8C8CF0) // Previous category (0x5C2670: stock wraps to custom)
#define _FECarSelectStateManager_HandlePadDownSlot ADDR(0x8C8C90) // Next category (0x5C26C0 = ScrollFilter(1), 0x5A5980: custom wraps to stock)

#define _FECarSelectStateManager_BuildCarListSlot ADDR(0x8C8D30)

#define FECARSELECTSTATEMANAGER_MODE 2 // int: 0, 3 and 4 have no filter
#define FECARSELECTSTATEMANAGER_FILTER 49 // unsigned int: game mode bits << 16 | category bit

inline bool(__thiscall* FECarSelectStateManager_HandlePadUp)(DWORD* StateManager) = (bool(__thiscall*)(DWORD*))ADDR(0x5C2670);
inline bool(__thiscall* FECarSelectStateManager_BuildCarList)(DWORD* StateManager) = (bool(__thiscall*)(DWORD*))ADDR(0x5C2E00);

bool __fastcall FECarSelectStateManager_HandlePadUp_Hook(DWORD* StateManager, void*);
bool __fastcall FECarSelectStateManager_HandlePadDown_Hook(DWORD* StateManager, void*);
bool __fastcall FECarSelectStateManager_BuildCarList_Hook(DWORD* StateManager, void*);

void __fastcall FECarSelectStateManager_InitFilter_Hook(DWORD* StateManager, void*);
