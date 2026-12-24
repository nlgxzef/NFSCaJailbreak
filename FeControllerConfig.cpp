#include "stdafx.h"
#include "PCControllerSettings.h"
#include "GameDevice.h"
#include "MemcardManager.h"
#include "HookReferences.h"
#include "DebugLog.h"
#include "FeControllerConfig.h"

int __fastcall FeControllerConfig_CreateSlots_Hook(FeControllerConfig* Screen)
{
	ControlsScreen = Screen;
	GrayedTexts.clear();
	return hb_FeControllerConfig_CreateSlots.fun(Screen);
}

void __fastcall FeControllerConfig_ToggleAssigning_Hook(FeControllerConfig* Screen)
{
	if (!Screen->IsAssigning && IsLockedControl(Screen, Screen->Scroller.currentDatum)) return;
	hb_FeControllerConfig_ToggleAssigning.fun(Screen);
}

int __fastcall FeControllerConfig_ClearBinding_Hook(FeControllerConfig* Screen)
{
	if (IsLockedControl(Screen, Screen->Scroller.currentDatum)) return 0;
	return hb_FeControllerConfig_ClearBinding.fun(Screen);
}
