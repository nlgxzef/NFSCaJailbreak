#pragma once

#include "InGameFunctions.h"
#include "Interfaces.h"
#include "ActionQueue.h"
#include "Defines.h"
#include "UTLCOMIUnknown.h"

// --- Input pausing like PC ([Input] PCInputPausing) ---
// PC pauses the input while the game loads and during scenes without player control, then reads the held keys again when the player gets the car.
// GVR cut it: pedals pressed (or set by the scene) before the countdown stayed on the car as they were.

struct SimActivity : UTLCOMIUnknown // Sim::IActivity, QuickGame in races and free roam
{
};

struct IStateManager : UTLCOMIUnknown // Sim::IStateManager
{
	bool ShouldPauseInput() { return VCall<bool>(this, 2); }
};

#define IStateManager_IHandle ADDR(0x61C840)

// SimSystem, same layout on PC
struct SimSystem
{
	BYTE Base[0x1C];
	float mSpeed;
	BYTE Unknown20[4];
	int mState; // 3 = running
	SimActivity* mActivity;
	bool mInputPaused;
};

static_assert(offsetof(SimSystem, mState) == 36);
static_assert(offsetof(SimSystem, mActivity) == 40);
static_assert(offsetof(SimSystem, mInputPaused) == 44);

#define _SimSystem_mSystem ADDR(0xB15508)     // SimSystem* Sim::Internal::mSystem

#define SIMSYSTEM_UPDATESTATE_CALL ADDR(0x70AF2E)
#define SIMSYSTEM_PAUSEINPUT_CALLS { ADDR(0x7056CC), ADDR(0x705745) }           // Sim::Suspend, Sim::SetStream

inline void(__thiscall* SimSystem_PauseInput)(SimSystem* System, bool Paused) = (void(__thiscall*)(SimSystem*, bool))ADDR(0x7055C0);

void SimSystem_InputPausing_Install();
