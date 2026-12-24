#include "stdafx.h"
#include "PhotoMode.h"
#include "ActionQueue.h"
#include "CarRenderInfo.h"
#include "DepthOfField.h"
#include "eViewPlatInfo.h"
#include "Settings.h"
#include "FEPhotoModeStateManager.h"
#include "FePhotoModeMenuScreen.h"
#include "SelectCarCameraMover.h"

static float Up, Down, Right, Left, ZoomOut, ZoomIn; // Held amounts: 0 when released

ActionQueue PhotoModeQueue; // Built while the screen is open in a race or free roam

static bool HasZoomAction = false; // Until the first one, the trigger messages work like the game's

bool HasQueue = false;

static void HandleAction(int ID, float Value)
{
	if (ID >= ACTION_FE_CAMERA_ALT_FIRST && ID <= ACTION_FE_CAMERA_ALT_LAST) ID += ACTION_FE_CAMERA_UP - ACTION_FE_CAMERA_ALT_FIRST;
	switch (ID)
	{
	case ACTION_FE_CAMERA_UP: Up = Value; break;
	case ACTION_FE_CAMERA_DOWN: Down = Value; break;
	case ACTION_FE_CAMERA_RIGHT: Right = Value; break;
	case ACTION_FE_CAMERA_LEFT: Left = Value; break;
	case ACTION_FE_CAMERA_ZOOM_OUT: ZoomOut = Value; HasZoomAction = true; break;
	case ACTION_FE_CAMERA_ZOOM_IN: ZoomIn = Value; HasZoomAction = true; break;
	}
}

// 0x8BE27C
void __fastcall FEPhotoModeStateManager_HandleScreenTick_Hook(FEPhotoModeStateManager* Manager)
{
	hb_FEPhotoModeStateManager_HandleScreenTick.fun(Manager); // Turns with the mouse, or stops the rotation

	FePhotoModeMenuScreen* Screen = *(FePhotoModeMenuScreen**)_FePhotoModeMenuScreen_sInstance;
	if (*(bool*)_FEPhotoModeStateManager_sIsInFE || !Screen || !Screen->mpCameraMover) return;

	if (!HasQueue)
	{
		ActionQueue_ActionQueue(&PhotoModeQueue, 0, ACTIONQUEUE_CONFIG_FRONTEND, "FePhotoModeMenuScreen", false);
		ActionQueue_Enable(&PhotoModeQueue, true);
		HasQueue = true;
		HasZoomAction = false;
		Up = Down = Right = Left = ZoomOut = ZoomIn = 0.0f;
	}

	ActionData* Action = nullptr;
	while (*ActionQueue_GetAction(&PhotoModeQueue, &Action))
	{
		HandleAction(Action->mID, Action->mValue);
		ActionQueue_PopAction(&PhotoModeQueue);
	}

	bool IsActive = Manager->mState <= 1;
	if (HasZoomAction) SelectCarCameraMover_SetZoomSpeed(Screen->mpCameraMover, IsActive ? (ZoomOut - ZoomIn) * PHOTOMODE_ZOOM_SPEED : 0.0f, true);
	if (!IsActive || *(bool*)_PhotoModeMouseDragging) return;
	if (Right != Left) SelectCarCameraMover_SetHRotateSpeed(Screen->mpCameraMover, Right - Left, true);
	if (Up != Down) SelectCarCameraMover_SetVRotateSpeed(Screen->mpCameraMover, Up - Down, true);
}
