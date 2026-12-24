#include "stdafx.h"
#include "AIVehicleHuman.h"
#include "DebugLog.h"
#include "Settings.h"
#include "GvrCheckpointManager.h"
#include "SimSystem.h"
#include "GlobalVariables.h"
#include "Interfaces.h"
#include "INIS.h"
#include "ITransmission.h"

// 0x410E40 (AIVehicleHuman::DoAutoReverse)
// GVR removed the shift to reverse when braking at a stop, the cabinet has its own reverse gear. Restore PC's (PC: sub_4193C0).
void __fastcall AIVehicleHuman_DoAutoReverse(AIVehicleHuman* Human, void*, float Gas, float Brake)
{
	// GVR forces the pedals when the race timer ran out or the player finished (AIVehicleHuman::FetchInput): a held brake, not the player's, so don't reverse with it
	if (*(bool*)_GvrRaceTimeExpiredInput || *(bool*)_GVRPlayerFinished) return;

	IVehicleAI* VehicleAI = Human;
	ITransmission* Transmission = (ITransmission*)VehicleAI->GetVehicle()->Find(ITransmission_IHandle);
	if (!Transmission) return;

	float Speed = VehicleAI->GetVehicle()->GetSpeed();

	if (Transmission->GetGear())
	{
		if (Speed < 2.5f && Brake > 0.0f && Gas == 0.0f)
		{
			if (DebugLogEnabled) DebugLog("AutoReverse: reverse, gas %.2f brake %.2f speed %.2f", Gas, Brake, Speed); // TEMPORARY: countdown revs
			Transmission->Shift(0); // Reverse
		}
	}
	else if (Speed > -5.0f && (Brake == 0.0f || Gas > 0.0f))
	{
		if (DebugLogEnabled) DebugLog("AutoReverse: first gear, gas %.2f brake %.2f speed %.2f", Gas, Brake, Speed); // TEMPORARY: countdown revs
		Transmission->Shift(2); // First gear
	}

	if (!Transmission->GetGear()) // In reverse, swap the gas and brake inputs
	{
		IInput* Input = Human;
		Input->SetControlGas(Brake);
		Input->SetControlBrake(Gas);
	}
}

injector::hook_back<void(__thiscall*)(IInputPlayer* Player)> hb_AIVehicleHuman_FetchInput;

// 0x4258A2, ActionQueue::Enable in AIVehicleHuman::FetchInput: GVR always enables the queue
void __fastcall AIVehicleHuman_FetchInput_Enable_Hook(ActionQueue* Queue, void*, bool)
{
	SimSystem* System = *(SimSystem**)_SimSystem_mSystem;
	ActionQueue_Enable(Queue, System && !System->mInputPaused);
}

// 0x425490 (AIVehicleHuman::FetchInput, PC: 0x4286F0)
// PC clears the car's input during scenes without player control. GVR still asks the scene, but ignores the answer.
void __fastcall AIVehicleHuman_FetchInput_Hook(IInputPlayer* Player, void*)
{
	AIVehicleHuman* Human = AIVehicleHuman::FromInputPlayer(Player);
	INIS* Scene = *(INIS**)_INIS_mInstance;

	if (Scene && !Scene->IsWorldMomement())
	{
		((IInput*)Human)->ClearInput();
		return;
	}

	hb_AIVehicleHuman_FetchInput.fun(Player);
}
