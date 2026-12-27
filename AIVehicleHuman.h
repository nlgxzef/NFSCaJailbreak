#pragma once

#include "InGameFunctions.h"
#include "Interfaces.h"
#include "ActionQueue.h"
#include "Defines.h"

struct AIVehicleHuman : AIVehicle
{
	static AIVehicleHuman* FromInputPlayer(IInputPlayer* Player) { return (AIVehicleHuman*)((BYTE*)Player - 0x294); } // Its IInputPlayer base
};
inline injector::hook_back<void(__thiscall*)(AIVehicleHuman* Human, float Gas, float Brake)> hb_AIVehicleHuman_DoAutoReverse;
void __fastcall AIVehicleHuman_DoAutoReverse(AIVehicleHuman* Human, void*, float Gas, float Brake);

// 0x410E40 (1 reference)
inline const GameAddress AIVehicleHuman_DoAutoReverse_Calls[] =
{
	0x42629B,
};

#define AIVEHICLEHUMAN_FETCHINPUT_ENABLE_CALL ADDR(0x4258A2)              // ActionQueue::Enable(true), PC: Enable(!paused)
#define _AIVehicleHuman_IInputPlayer_vtable_FetchInput ADDR(0x8ABEE4)

void __fastcall AIVehicleHuman_FetchInput_Enable_Hook(ActionQueue* Queue, void*, bool);

void __fastcall AIVehicleHuman_FetchInput_Hook(IInputPlayer* Player, void*);

extern injector::hook_back<void(__thiscall*)(IInputPlayer* Player)> hb_AIVehicleHuman_FetchInput;
