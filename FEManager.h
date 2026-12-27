#pragma once

#include "InGameFunctions.h"
#include "FEStateManager.h"

// bTNode in FEStateManager::mStateOptions: the option to highlight when the screen of that state comes back (FEStateManager::SetInitialOption, 0x544530)
struct FEStateOption
{
	FEStateOption* Next;
	FEStateOption* Prev;
	int State;
	unsigned int Option;
};

#ifndef CARBONRELEASE_JUNE // Not in the June exe
inline void(*FEShutdown)() = (void(*)())ADDR(0x541D10); // Frees FE objects and user profiles, then destroys FEManager (and its state managers)
#else
inline void(*FEShutdown)() = nullptr;
#endif
inline void*(__thiscall* FEManager_GetUserProfile)(void* FEManager, int Index) = (void*(__thiscall*)(void*, int))ADDR(0x521CD0);

extern bool IsFEShuttingDown;
void FEShutdown_Hook();
void UnloadTrackAndRegion_Hook();
inline decltype(FEStateManager_OnPadButton) FEManager_OnPadButton_Original;
inline injector::hook_back<decltype(FEShutdown)> hb_FEShutdown;
inline injector::hook_back<decltype(UnloadTrackAndRegion)> hb_UnloadTrackAndRegion;
void __fastcall FEManager_OnPadButton_Hook(FEStateManager* FEManager, void*, int PadButton);

#define _FEManager_mInstance ADDR(0xA0B21C) // FEManager* (FEStateManager root)
#define FEMANAGER_EVENTHASH 0xEC // FEManager::mEventHash: the event to select when the Challenge Series list comes back after a race

inline void(__cdecl* FEManager_Update)() = (void(__cdecl*)())ADDR(0x563000);

#define _FEManager_vtable ADDR(0x8BEDF0) // FEManager vtable

inline int(__thiscall* FEManager_GetGarageType)(void* FEManager) = (int(__thiscall*)(void*))ADDR(0x521CE0);
inline const char*(__thiscall* FEManager_GetGaragePrefixFromType)(void* FEManager, int GarageType) = (const char*(__thiscall*)(void*, int))ADDR(0x521CF0);
