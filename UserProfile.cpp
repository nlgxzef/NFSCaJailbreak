#include "stdafx.h"
#include "UserProfile.h"
#include "FEPlayerCarDB.h"
#include "VideoSettings.h"

// 0x4A2D73 (UserProfile::Default, call UserProfile::DefaultQuickRaceSettings)
void __fastcall UserProfile_DefaultQuickRaceSettings_Hook(UserProfile* Profile, void*)
{
	FEPlayerCarDB_Default(&Profile->mCarStable);
	hb_UserProfile_DefaultQuickRaceSettings.fun(Profile);
}

// 0x4A2D7E (UserProfile::Default, OptionsSettings::Default)
// Widescreen on by default with the HUD fix (it's in the video settings), saved profiles keep theirs
void __fastcall UserProfile_DefaultOptionsSettings_Hook(OptionsSettings* Settings, void*)
{
	hb_UserProfile_DefaultOptionsSettings.fun(Settings);
	Settings->TheVideoSettings.WideScreen = GetDefaultWidescreen();
}
