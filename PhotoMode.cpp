#include "stdafx.h"
#include "PhotoMode.h"
#include "ActionQueue.h"
#include "CarRenderInfo.h"
#include "DepthOfField.h"
#include "eViewPlatInfo.h"
#include "Settings.h"
#include "FePhotoModeMenuScreen.h"
#include "FEPhotoModeStateManager.h"
#include "SelectCarCameraMover.h"
#include "VehicleRenderConn.h"



float CameraRadiusMax = SELECTCARCAMERAMOVER_PC_RADIUS_MAX;


void PhotoMode_Install()
{
	if (PhotoModeControls)
	{
		hb_FEPhotoModeStateManager_HandleScreenTick.fun = injector::ReadMemory<decltype(hb_FEPhotoModeStateManager_HandleScreenTick.fun)>(FEPHOTOMODESTATEMANAGER_VTABLE_HANDLESCREENTICK, true);
		injector::WriteMemory(FEPHOTOMODESTATEMANAGER_VTABLE_HANDLESCREENTICK, FEPhotoModeStateManager_HandleScreenTick_Hook, true);
		hb_FePhotoModeMenuScreen_Destructor.fun = injector::MakeCALL(FEPHOTOMODEMENUSCREEN_DTOR_CALL, FePhotoModeMenuScreen_Destructor_Hook, true).get();
	}

	// GVR lets the garage and photo mode camera go 12 m away
	if (PCCarCameraZoomLimit != CARCAMERAZOOMLIMIT_GVR)
	{
		injector::WriteMemory<const float*>(SELECTCARCAMERAMOVER_RADIUS_MAX_COMPARE, &CameraRadiusMax, true);
		injector::WriteMemory<const float*>(SELECTCARCAMERAMOVER_RADIUS_MAX_LOAD, &CameraRadiusMax, true);
		if (PCCarCameraZoomLimit == CARCAMERAZOOMLIMIT_PC_LARGE_TRAFFIC_GVR)
		{
			hb_SelectCarCameraMover_Update.fun = injector::ReadMemory<decltype(hb_SelectCarCameraMover_Update.fun)>(SELECTCARCAMERAMOVER_VTABLE_UPDATE, true);
			injector::WriteMemory(SELECTCARCAMERAMOVER_VTABLE_UPDATE, SelectCarCameraMover_Update_Hook, true);
		}
	}
}
