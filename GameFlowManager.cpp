#include "stdafx.h"
#include "ScreenPrintf.h"
#include "Settings.h"
#include "GlobalVariables.h"
#include "WidescreenHUD.h"
#include "Interfaces.h"
#include "GRaceStatus.h"
#include "DebugLog.h"
#include "Attrib.h"
#include "CameraMover.h"
#include "GameFlowManager.h"

// DisplayLoadingTime (PS3): GameFlowManager::SetState calls it with the old and new state
static void DisplayLoadingTime(int OldState, int NewState)
{
	static unsigned int LoadingTimeTicker;
	const char* Name;

	switch (NewState)
	{
	case GAMEFLOW_STATE_LOADING_REGION:
	case GAMEFLOW_STATE_LOADING_TRACK:
	case GAMEFLOW_STATE_LOADING_FRONTEND:
		LoadingTimeTicker = bGetTicker();
		return;
	}
	switch (OldState)
	{
	case GAMEFLOW_STATE_LOADING_REGION: Name = "STOP_LOADING_REGION"; break;
	case GAMEFLOW_STATE_LOADING_TRACK: Name = "STOP_LOADING_TRACK"; break;
	case GAMEFLOW_STATE_LOADING_FRONTEND: Name = "STOP_LOADING_FRONTEND"; break;
	default: return;
	}
	if (!LoadingTimeTicker) return;

	float Elapsed = bGetTickerDifference(LoadingTimeTicker, bGetTicker());
	LoadingTimeTicker = 0;
	ScreenPrintf(-300, 180, 3.0f, 0x7FFF0000, "%s; elapse time = %1.f milliseconds.", Name, Elapsed);
}

// GameFlowManager::SetState (PS3), inlined in the arcade build: the state writes call this through GameFlowManager_SetState_Stub
static void __cdecl GameFlowManager_SetState(int State)
{
	int OldState = *(int*)_GameFlowManagerState;
	*(int*)_GameFlowManagerState = State;
	if (DoScreenPrintf && ScreenPrintfLoadingTime) DisplayLoadingTime(OldState, State);
}

// Replaces "mov TheGameFlowManager.CurrentGameFlowState, State" with "push State; call": keeps every register and the flags (0x651BF1 is followed by a jz)
__declspec(naked) void GameFlowManager_SetState_Stub()
{
	__asm
	{
		pushfd
		pushad
		push dword ptr[esp + 0x28] // State (after the 9 saved dwords and the return address)
		call GameFlowManager_SetState
		add esp, 4
		popad
		popfd
		ret 4
	}
}
