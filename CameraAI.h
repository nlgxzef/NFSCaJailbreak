#pragma once

#include "ActionQueue.h"
#include "Attrib.h"
#include "Interfaces.h"
#include "Defines.h"
#include "IVehicle.h"

// Debug cameras: the world camera (CDActionDebug) and the watch car camera (CDActionDebugWatchCar) are still in the arcade.
// The dev builds' Director::SelectDebugAction (PS3 0xDE294) started the world camera with CAMERAACTION_DEBUG from the Director's own action queue,
// the watch car camera was in the debug menu. PC and arcade lost that function, but not the queue or its "debug" controller config in attributes.bin:
// Backspace = CAMERAACTION_DEBUG, numpad 8/2/4/6 = move, 7/1 = up and down, 9/3 and 0/. = look, - = turbo, + = super turbo, backslash = car to the camera.

struct AttribStringKey // Attrib::StringKey (PS3 symbols)
{
	Hash mHash;
	const char* mString;
};

struct CameraAIAction; // CameraAI::Action
struct CameraAIAction_vtable
{
	void* Destructor;
	void* Unknown[2];
	const AttribStringKey*(__thiscall* GetName)(CameraAIAction* Action);
	void(__thiscall* GetNext)(CameraAIAction* Action, AttribStringKey* Next);
};

struct CameraAIAction
{
	CameraAIAction_vtable* vtable;
};

struct CameraAIDirector // CameraAI::Director (PS3 symbols). The arcade's is 4 bytes bigger, after mInputQ
{
	void* vtable;
	int mViewID; // EVIEW_ID
	void* mCarHandle; // HSIMABLE
	void* mCarHandleOverride; // HSIMABLE
	AttribStringKey mDesiredMode;
	CameraAIAction* mAction;
	ActionQueue mInputQ;
};

static_assert(offsetof(CameraAIDirector, mAction) == 24);
static_assert(offsetof(CameraAIDirector, mInputQ) == 28);

#define _CameraDebugWatchCar ADDR(0x9FC121)     // bool, CDActionDebugWatchCar::GetNext goes back to the previous camera without it
#define _WatchCar_ToggleCar ADDR(0x9FC144)      // int, car index in the vehicle list, the game takes it modulo the number of cars
#define _WatchCar_ToggleCarList ADDR(0x9FC148)  // int, eVehicleList
#define _DebugCamera_TurboSpeed ADDR(0x9C1944)  // float, 0.075 (PC 0xA4F74C: 3.06)
#define DEBUGCAMERA_TURBOSPEED_PC 3.06f
#define CAMERAAI_DIRECTOR_SELECTACTION_CALL ADDR(0x46CF45) // CameraAI::Director::Update

#define CAMERA_ACTION_DRIVE "CDActionDrive"
#define CAMERA_ACTION_DEBUG "CDActionDebug"
#define CAMERA_ACTION_DEBUGWATCHCAR "CDActionDebugWatchCar"

inline injector::hook_back<void(__thiscall*)(CameraAIDirector* Director)> hb_CameraAIDirector_SelectAction;
void __fastcall CameraAIDirector_SelectAction_Hook(CameraAIDirector* Director, void*);
IVehicle* GetWatchedCar(); // The first player's watch car camera's car, nullptr when that camera is off or on the player's own car
void DebugCameras_Install();
