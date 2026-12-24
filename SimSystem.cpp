#include "stdafx.h"
#include "SimSystem.h"
#include "GlobalVariables.h"
#include "DebugLog.h"
#include "Settings.h"
#include "AIVehicleHuman.h"

static injector::hook_back<double(__thiscall*)(SimSystem* System)> hb_SimSystem_UpdateState;

// 0x7055C0 (SimSystem::PauseInput, PC: 0x764BC0)
// GVR left the loop over the action queues without anything in it. The original sets the flag and clears the player's car input.
static void __fastcall SimSystem_PauseInput_Hook(SimSystem* System, void*, bool Paused)
{
	if (System->mInputPaused != Paused)
	{
		ActionQueue** Queues = *(ActionQueue***)_ActionQueue_List;
		unsigned int Count = *(unsigned int*)_ActionQueue_ListCount, Switched = 0;

		for (unsigned int i = 0; i < Count; i++)
		{
			if (ActionQueue_IsEnabled(Queues[i]) == Paused && Queues[i]->mAttributes.mLayout->Pausable)
			{
				ActionQueue_Enable(Queues[i], !Paused); // Enabling flushes the queue, so held keys are sent again
				Switched++;
			}
		}

		if (DebugLogEnabled) DebugLog("InputPausing: input %s, %u of %u queues switched", Paused ? "paused" : "on", Switched, Count); // TEMPORARY: race starts
	}

	SimSystem_PauseInput(System, Paused);
}

// 0x70AE40 (SimSystem::UpdateState, PC: 0x76ACE0)
static double __fastcall SimSystem_UpdateState_Hook(SimSystem* System, void*)
{
	double TimeStep = hb_SimSystem_UpdateState.fun(System);

	if (System->mActivity)
	{
		IStateManager* StateManager = (IStateManager*)System->mActivity->Find(IStateManager_IHandle);
		if (StateManager) SimSystem_PauseInput_Hook(System, nullptr, StateManager->ShouldPauseInput());
	}

	return TimeStep;
}

void SimSystem_InputPausing_Install()
{
	hb_SimSystem_UpdateState.fun = injector::MakeCALL(SIMSYSTEM_UPDATESTATE_CALL, SimSystem_UpdateState_Hook, true).get();
	for (DWORD Call : SIMSYSTEM_PAUSEINPUT_CALLS) injector::MakeCALL(Call, SimSystem_PauseInput_Hook, true);
	injector::MakeCALL(AIVEHICLEHUMAN_FETCHINPUT_ENABLE_CALL, AIVehicleHuman_FetchInput_Enable_Hook, true);

	hb_AIVehicleHuman_FetchInput.fun = injector::ReadMemory<decltype(hb_AIVehicleHuman_FetchInput.fun)>(_AIVehicleHuman_IInputPlayer_vtable_FetchInput, true);
	injector::WriteMemory(_AIVehicleHuman_IInputPlayer_vtable_FetchInput, AIVehicleHuman_FetchInput_Hook, true);
}
