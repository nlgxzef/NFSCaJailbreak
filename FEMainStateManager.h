#pragma once

#include "FEStateManager.h"

#define FEMAINSTATEMANAGER_HANDLEEASTEREGG ADDR(0x8C52F8) // vtable
#define FEMAINSTATEMANAGER_HANDLEENTERCOMPLETE ADDR(0x8C52FC) // vtable
#define FEMAINSTATEMANAGER_STATE_EASTEREGG 25 // OK dialog with EasterEggs::UnlockMessage

inline injector::hook_back<void(__thiscall*)(FEStateManager* StateManager, int Item)> hb_FEMainStateManager_HandleEasterEgg;
void __fastcall FEMainStateManager_HandleEasterEgg_Hook(FEStateManager* StateManager, void*, int Item);
inline injector::hook_back<void(__thiscall*)(FEStateManager* StateManager)> hb_FEMainStateManager_HandleEnterComplete;
void __fastcall FEMainStateManager_HandleEnterComplete_Hook(FEStateManager* StateManager);
