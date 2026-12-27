#pragma once

#include "ActionQueue.h"

struct SelectCarCameraMover;

// --- Photo mode in races and free roam ([Input] PhotoModeControls) and the car camera's zoom limit ([Display] PCCarCameraZoomLimit) ---
// In the front end FeGarageMain turns the camera with its own ActionQueue. In races FEPhotoModeStateManager only reads the mouse (PC and GVR),
// PS3's FePhotoModeMenuScreen has an ActionQueue for the rotation (HandleInput, 0x2788A0). The zoom starts on a trigger message, and nothing stops it on release.
#define FEPHOTOMODESTATEMANAGER_VTABLE_HANDLESCREENTICK ADDR(0x8BE27C) // 0x529270

#define _FEPhotoModeStateManager_sIsInFE ADDR(0x9D120C) // bool

struct FEPhotoModeStateManager
{
	void* vtable;
	unsigned int mState; // 0, 1 = the photo mode screen, more = a dialog
};

inline injector::hook_back<void(__thiscall*)(FEPhotoModeStateManager* Manager)> hb_FEPhotoModeStateManager_HandleScreenTick;
void __fastcall FEPhotoModeStateManager_HandleScreenTick_Hook(FEPhotoModeStateManager* Manager);

extern bool HasQueue;

extern ActionQueue PhotoModeQueue;
