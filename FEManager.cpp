#include "stdafx.h"
#include "FEManager.h"
#include "GameFlowManager.h"

// 0x657649 (CloseEverything, call FE shutdown)
// The FE shutdown frees the user profiles before FEManager destroys the state manager stack,
// so state managers must not touch the profile while it runs.
bool IsFEShuttingDown = false;

void FEShutdown_Hook()
{
	IsFEShuttingDown = true;
	hb_FEShutdown.fun();
	IsFEShuttingDown = false;
}

// 0x549F4C (FEManager quit to FE, after a race)
// GVR removed the front end load from the end of the race: the cabinet quits after a race, so it only unloads the track
// and region and the game flow stays at UNLOADING_REGION with a black screen. Load the front end afterwards like PC (UnloadTrack).
void UnloadTrackAndRegion_Hook()
{
	hb_UnloadTrackAndRegion.fun();
	GameFlowManager_LoadFrontend((void*)_TheGameFlowManager);
}

// 0x8BEDF8 (FEManager vtable, OnPadButton)
// In the front end FEManager keeps PAD_BUTTON0 for the messenger (PC/PS3, GVR drops it), so the debug car customize screen
// never gets it and its help list (HandlePadButton0) can't be toggled. Pass it down the state managers there.
void __fastcall FEManager_OnPadButton_Hook(FEStateManager* FEManager, void*, int PadButton)
{
	if (PadButton == 0 && injector::ReadMemory<int>(_GameFlowManagerState) == GAMEFLOW_STATE_IN_FRONTEND)
	{
		// The manager FEStateManager::OnPadButton ends up at
		FEStateManager* ActiveManager = FEManager;
		while (ActiveManager->mChildManager && ActiveManager->mChildManager->mSubState != -1) ActiveManager = ActiveManager->mChildManager;

		if (ActiveManager->vtable == (void**)_FEDebugCarStateManager_vtable)
		{
			FEStateManager_OnPadButton(FEManager, PadButton);
			return;
		}
	}

	FEManager_OnPadButton_Original(FEManager, PadButton);
}
