#pragma once

#include "InGameFunctions.h"
#include "UserProfile.h"
#include "Defines.h"
#include "IMemcardSavable.h"

// PS3 symbols, Arcade layout
struct Unlockable // UnlockSystem::Unlockable
{
	Hash Id;
	bool IsNew;
};

struct UnlockSystem : IMemcardSavable
{
	Unlockable* mUnlockedUnlockables; // 1000
	int mUnlockableCount;
	int mUnlockedCarCount;
	int mUnlockedVisualCount;
	int mUnlockedPerfCount;
	void* mContentManager; // PCContentManager
};

static_assert(offsetof(UnlockSystem, mUnlockedUnlockables) == 16);
static_assert(sizeof(UnlockSystem) == 40);

#define _UnlockSystem_sInstance ADDR(0x9FE614)
inline bool(__thiscall* UnlockSystem_IsUnlocked)(UnlockSystem* System, Hash Id) = (bool(__thiscall*)(UnlockSystem*, Hash))ADDR(0x487D50); // True for everything with UnlockAllThings

#define _IsCollectorsEdition ADDR(0xA2722F) // bool IsCollectorsEdition (PC: 0xA631E8). Only read by the game: PC's exe has it at 1, the arcade's at 0
#define COLLECTORSEDITION_FILE "GLOBAL\\InGameC.bun" // Only comes with the Collector's Edition

bool HasCollectorsEditionFile();
bool UnlockSystem_IsCarUnlocked(UnlockSystem* System, unsigned int Handle);
