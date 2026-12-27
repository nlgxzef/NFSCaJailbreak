#pragma once

#include "InGameFunctions.h"
#include "FEPlayerCarDB.h"
#include "FEManager.h"
#include "Defines.h"
#include "GlobalVariables.h"
#include "IMemcardSavable.h"
#include "OptionsSettings.h"

#define USERPROFILE_ONLINEXPLEVEL 0x2E71C

struct UserProfile : IMemcardSavable
{
	char mName[32];
	BYTE mPlaylist[0x200]; // Jukebox
	unsigned int mEasterEggs;
	FEPlayerCarDB mCarStable;
	OptionsSettings mOptionsSettings;
	BYTE Unknown[USERPROFILE_ONLINEXPLEVEL - 154328 - sizeof(OptionsSettings)];
	int mOnlineXPLevel; // Highest online level whose rewards were given, saved
};

static_assert(offsetof(UserProfile, mCarStable) == 564);
static_assert(offsetof(UserProfile, mOptionsSettings) == 154328);
static_assert(offsetof(UserProfile, mOnlineXPLevel) == USERPROFILE_ONLINEXPLEVEL);
static_assert(offsetof(UserProfile, mOptionsSettings.TheVideoSettings.FEScale) == 154344);
static_assert(offsetof(UserProfile, mOptionsSettings.TheVideoSettings.WideScreen) == 154356);

inline void(__thiscall* UserProfile_DefaultQuickRaceSettings)(UserProfile* Profile) = (void(__thiscall*)(UserProfile*))ADDR(0x483A10);

inline UserProfile* GetUserProfile(int Index)
{
	void* FEManager = *(void**)_FEManager;
	return FEManager ? (UserProfile*)FEManager_GetUserProfile(FEManager, Index) : nullptr;
}

inline injector::hook_back<decltype(UserProfile_DefaultQuickRaceSettings)> hb_UserProfile_DefaultQuickRaceSettings;
void __fastcall UserProfile_DefaultQuickRaceSettings_Hook(UserProfile* Profile, void*);
inline injector::hook_back<decltype(OptionsSettings_Default)> hb_UserProfile_DefaultOptionsSettings;
void __fastcall UserProfile_DefaultOptionsSettings_Hook(OptionsSettings* Settings, void*);

#define USERPROFILE_SIZE 190240 // Arcade allocation (0x521C06; PC: 183840)
