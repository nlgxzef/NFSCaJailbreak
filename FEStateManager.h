#pragma once

#include "Defines.h"

struct FEStateOption;

// PS3 layout, same on Arcade
struct FEStateManager
{
	void** vtable;
	int mCurState;
	int mEntryPoint;
	int mExitPoint;
	int mNextState;
	int mPrevState;
	int mSubState;
	char mLastScreenPushed[128];
	char* mNextScreen;
	bool mNextStateValid;
	bool mExitingAllStateManagers;
	int mNumScreensPushed;
	int mNumScreensToPop;
	FEStateManager* mParentManager;
	FEStateManager* mChildManager;
	FEStateManager* mNextManager;
	BYTE mStateOptions[8]; // bTList<FEStateOption>
	bool mCanSkipMovie;
};

static_assert(offsetof(FEStateManager, mSubState) == 0x18);

inline void(__thiscall* FEStateManager_PushChildManager)(FEStateManager* StateManager, FEStateManager* Child, int NextState) = (void(__thiscall*)(FEStateManager*, FEStateManager*, int))ADDR(0x533260);
inline void(__thiscall* FEStateManager_SwitchChildManager)(FEStateManager* StateManager, FEStateManager* Child, int NextState, int NumScreensToPop) = (void(__thiscall*)(FEStateManager*, FEStateManager*, int, int))ADDR(0x54E020); // Leaves the current screen(s) first, as FEQuickRaceStateManager::GotoCarSelectFromOptions

inline void(__thiscall* FEStateManager_OnPadButton)(FEStateManager* StateManager, int PadButton) = (void(__thiscall*)(FEStateManager*, int))ADDR(0x5271D0);

inline void(__thiscall* FEStateManager_ChangeState)(FEStateManager* StateManager, int State) = (void(__thiscall*)(FEStateManager*, int))ADDR(0x526EC0); // Then HandleStateChange

inline void(__thiscall* FEStateManager_OnOptionSelected)(FEStateManager* StateManager, unsigned int Option, int Button) = (void(__thiscall*)(FEStateManager*, unsigned int, int))ADDR(0x5332E0); // Sends it to the active child
inline void(__thiscall* FEStateManager_ShowDialog)(FEStateManager* StateManager, int State) = (void(__thiscall*)(FEStateManager*, int))ADDR(0x527810); // Changes state, then HandleStateChange and HandleShowDialog
inline void(__thiscall* FEStateManager_PopBack)(FEStateManager* StateManager, int State) = (void(__thiscall*)(FEStateManager*, int))ADDR(0x54E100);

inline void(__thiscall* FEStateManager_Push)(FEStateManager* StateManager, const char* Screen, int State) = (void(__thiscall*)(FEStateManager*, const char*, int))ADDR(0x53D1C0);
inline void(__thiscall* FEStateManager_Switch)(FEStateManager* StateManager, const char* Screen, int State, int NumScreensToPop) = (void(__thiscall*)(FEStateManager*, const char*, int, int))ADDR(0x54E080);
inline void(__thiscall* FEStateManager_ExitToParent)(FEStateManager* StateManager) = (void(__thiscall*)(FEStateManager*))ADDR(0x54E060);
inline bool(__thiscall* FEStateManager_IsGameMode)(FEStateManager* StateManager, int Mode) = (bool(__thiscall*)(FEStateManager*, int))ADDR(0x526F70);

inline void(__thiscall* FEStateManager_AddStateOption)(FEStateManager* StateManager, FEStateOption* StateOption) = (void(__thiscall*)(FEStateManager*, FEStateOption*))ADDR(0x5ABD70);
static_assert(offsetof(FEStateManager, mChildManager) == 0xB0);
static_assert(sizeof(FEStateManager) == 0xC4);
