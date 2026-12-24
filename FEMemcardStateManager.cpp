#include "stdafx.h"
#include "MemcardManager.h"
#include "ArcadeCareer.h"
#include "PCControllerSettings.h"
#include "DebugLog.h"
#include "FEObject.h"
#include "FEBootFlowStateManager.h"
#include "ArcadePresets.h"
#include "CustomStrings.h"
#include "UserProfile.h"
#include "Settings.h"
#include "GameDevice.h"
#include "HookReferences.h"
#include "ResourceFiles.h"
#include "Languages.h"
#include "PresetCar.h"
#include "GlobalVariables.h"
#include "InGameFunctions.h"
#include "FEManager.h"
#include "FEMemcardStateManager.h"

// 0x57267F, 0x575905
void __fastcall FEMemcardStateManager_ShowAutosaveIcon_Hook(FEMemcardStateManager* StateManager, void*)
{
	if (!StateManager->mAutosaveIconShown) IconShownTime = GetTickCount();
	IconState = AUTOSAVEICON_NONE;
	FEMemcardStateManager_ShowAutosaveIcon(StateManager);
	IconEventsToFix = true;
}

// 0x553FD9: the save is done, MemcardManager_Update_Hook unloads the package later
void __fastcall FEMemcardStateManager_HideAutosaveIcon_Hook(FEMemcardStateManager* StateManager, void*)
{
	if (!StateManager->mAutosaveIconShown) return;
	StateManager->mAutosaveIconShown = false;
	IconState = AUTOSAVEICON_WAITING;
	DebugLog("AutosaveIcon: saved in %u ms", GetTickCount() - IconShownTime);
}
