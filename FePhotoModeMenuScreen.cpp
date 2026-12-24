#include "stdafx.h"
#include "PhotoMode.h"
#include "ActionQueue.h"
#include "CarRenderInfo.h"
#include "DepthOfField.h"
#include "eViewPlatInfo.h"
#include "Settings.h"
#include "FePhotoModeMenuScreen.h"
#include "FEPhotoModeStateManager.h"

// 0x56B943
void __fastcall FePhotoModeMenuScreen_Destructor_Hook(FePhotoModeMenuScreen* Screen)
{
	if (HasQueue)
	{
		ActionQueue_Enable(&PhotoModeQueue, false);
		ActionQueue_dtActionQueue(&PhotoModeQueue);
		HasQueue = false;
	}
	hb_FePhotoModeMenuScreen_Destructor.fun(Screen);
}
