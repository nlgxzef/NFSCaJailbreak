#pragma once

#include "Defines.h"
#include "FEStateManager.h"

// PS3 symbols, same on Arcade
struct FEMemcardStateManager : FEStateManager
{
	BYTE UnknownC4[4];
	bool mAutosaveIconShown;
};
static_assert(offsetof(FEMemcardStateManager, mAutosaveIconShown) == 200);

inline void(__thiscall* FEMemcardStateManager_ShowAutosaveIcon)(FEMemcardStateManager* StateManager) = (void(__thiscall*)(FEMemcardStateManager*))ADDR(0x546C60);

void __fastcall FEMemcardStateManager_ShowAutosaveIcon_Hook(FEMemcardStateManager* StateManager, void*);
void __fastcall FEMemcardStateManager_HideAutosaveIcon_Hook(FEMemcardStateManager* StateManager, void*);

// Mode 1: the autosave flow (FEManager::HandleAutosave 0x563130), 13: save
inline FEStateManager*(__cdecl* FEMemcardStateManager_CreateInstance)(FEStateManager* Parent, int Mode) = (FEStateManager*(__cdecl*)(FEStateManager*, int))ADDR(0x55E9D0);
