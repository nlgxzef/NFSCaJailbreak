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
#include "ArcadeCareer.h"
#include "Languages.h"
#include "PostRaceResultsScreen.h"
#include "MenuScreen.h"
#include "EAXSound.h"

// 0x53B99D (call MenuScreen::BaseNotifySound): PS3 prints the FE message, its sound and the screen's override.
// The arcade build still makes these texts but only logs them; the sound the screen picks is the one it plays (PlayUISoundFX), -1 when none.
int __fastcall MenuScreen_BaseNotifySound_Hook(void* MenuScreen, void*, unsigned int Message, FEObject* Object, unsigned int ControllerMask, unsigned int PackagePtr)
{
	if (!DoScreenPrintf || !ScreenPrintfFESounds) return hb_MenuScreen_BaseNotifySound.fun(MenuScreen, Message, Object, ControllerMask, PackagePtr);

	int Index = -1;
	int Trigger = MenuScreen_GetSoundTriggerFromFEMsg(MenuScreen, Message, &Index);

	InBaseNotifySound = true;
	BaseNotifySoundPlayed = -1;
	int Result = hb_MenuScreen_BaseNotifySound.fun(MenuScreen, Message, Object, ControllerMask, PackagePtr);
	InBaseNotifySound = false;

	if (Trigger != -1)
	{
		char Text[256], Override[256] = "";
		sprintf_s(Text, "FEngMsg: %X,  Index: %3d,  Sound: %s", Message, Index, GetFESoundName(Trigger));
		if (Trigger != BaseNotifySoundPlayed) sprintf_s(Override, "ScreenOverrideUsed: %s", GetFESoundName(BaseNotifySoundPlayed));
		ScreenPrintf(-300, -70, 15.0f, "%s", Text);
		ScreenPrintf(-300, -55, 15.0f, "%s", Override);
	}
	return Result;
}
