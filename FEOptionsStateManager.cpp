#include "stdafx.h"
#include "DALIDs.h"
#include "FEOptionsStateManager.h"
#include "ArcadeCareer.h"
#include "Languages.h"
#include "FELayout.h"
#include "FEOption.h"
#include "FeOptionsScreen.h"
#include "Settings.h"
#include "GlobalVariables.h"
#include "CustomStrings.h"
#include "VideoSettings.h"
#include "PCFNGs.h"

// 0x56CEDC (FEOptionsStateManager::SetupPCVideoBasic, AddDalOption resolution)
// Window mode goes after the resolution.
void __fastcall SetupPCVideoBasic_AddResolution_Hook(FeOptionsScreen* OptionsScreen, void*, int ValueID)
{
	hb_SetupPCVideoBasic_AddResolution.fun(OptionsScreen, ValueID);
	AddListDalOption(OptionsScreen, DAL_WINDOW_MODE, "OPTION_VIDEO_WINDOW_MODE", WindowModeKeys, WINDOWMODE_COUNT);
}

// 0x5687B1 (FeOptionsScreen::AddDalOption, AddOption): remember the option it made
FEWidget* LastDalOption;
ScrollOption* LastDalScrollOption;

ScrollOption* __fastcall AddDalOption_AddOption_Hook(FeOptionsScreen* OptionsScreen, void*, Hash OptionName, FEWidget* Option)
{
	LastDalOption = Option;
	LastDalScrollOption = hb_AddDalOption_AddOption.fun(OptionsScreen, OptionName, Option);
	return LastDalScrollOption;
}

// --- Time of Day preview ([Display] TimeOfDayPreview)
// The slider gets its own copy of the FEFloatOption vtable, so its destructor tells when the screen is gone
#define TIMEOFDAYPREVIEW_FADER "MASTER_FADER" // FeOptionsScreen.fng: full screen black image, alpha 120
static FeOptionsScreen* TimeOfDayOptionsScreen;
static FEWidget* TimeOfDayOption;
static ScrollOption* TimeOfDayScrollOption;
static void* TimeOfDayOptionVtable[FEFLOATOPTION_VTABLE_SIZE];
static bool TimeOfDayPreviewOn;

static void* __fastcall TimeOfDayOption_Destructor(FEWidget* Option, void*, int Flags)
{
	if (Option == TimeOfDayOption)
	{
		TimeOfDayOptionsScreen = nullptr;
		TimeOfDayOption = nullptr;
		TimeOfDayScrollOption = nullptr;
		TimeOfDayPreviewOn = false; // The fader goes with the package
	}
	return ((void*(__thiscall*)(FEWidget*, int))((void**)_FEFloatOption_vtable)[FEWIDGET_VTABLE_DESTRUCTOR])(Option, Flags);
}

static void SetupTimeOfDayOption(FeOptionsScreen* OptionsScreen, FEWidget* Option, ScrollOption* Scroll)
{
	if (!Option || !Scroll || *(void**)Option != (void*)_FEFloatOption_vtable) return;

	if (!TimeOfDayOptionVtable[0])
	{
		memcpy(TimeOfDayOptionVtable, (void*)_FEFloatOption_vtable, sizeof(TimeOfDayOptionVtable));
		TimeOfDayOptionVtable[FEWIDGET_VTABLE_DESTRUCTOR] = TimeOfDayOption_Destructor;
	}

	*(void**)Option = TimeOfDayOptionVtable;
	TimeOfDayOptionsScreen = OptionsScreen;
	TimeOfDayOption = Option;
	TimeOfDayScrollOption = Scroll;
	TimeOfDayPreviewOn = false;
}

// Every frame (eTimeOfDayLighting::UpdateTime)
void UpdateTimeOfDayPreview()
{
	bool On = TimeOfDayOptionsScreen && *(int*)_GameFlowManagerState == GAMEFLOW_STATE_RACING && TimeOfDayOptionsScreen->Options.pCurrentNode == TimeOfDayScrollOption;
	if (On == TimeOfDayPreviewOn) return;
	TimeOfDayPreviewOn = On;
	FEObject* Fader = (FEObject*)FEngFindObject(TimeOfDayOptionsScreen->Menu.PackageFilename, bStringHash(TIMEOFDAYPREVIEW_FADER));
	if (Fader) FEObject_SetVisibility(Fader, !On);
}

bool IsTimeOfDayPreviewOn()
{
	return TimeOfDayPreviewOn;
}

// Brightness goes through IDirect3DDevice9::SetGammaRamp, which only works in exclusive full screen (eGamma.h).
// The brightness slider gets its own copy of the FEFloatOption vtable, so the game keeps it greyed out (no input, FEWidget::bEnabled) in the other window modes.
FEWidget* BrightnessOption;
void* BrightnessOptionVtable[FEFLOATOPTION_VTABLE_SIZE];

bool IsBrightnessAvailable()
{
	return WindowMode == WINDOWMODE_FULLSCREEN;
}

void* __fastcall BrightnessOption_Destructor(FEWidget* Option, void*, int Flags)
{
	if (Option == BrightnessOption) BrightnessOption = nullptr;
	return ((void*(__thiscall*)(FEWidget*, int))((void**)_FEFloatOption_vtable)[FEWIDGET_VTABLE_DESTRUCTOR])(Option, Flags);
}

void __fastcall BrightnessOption_Enable(FEWidget* Option, void*, bool Enable)
{
	Option->bEnabled = Enable && IsBrightnessAvailable();
}

int __fastcall BrightnessOption_Draw(FEWidget* Option)
{
	Option->bEnabled = IsBrightnessAvailable();
	return ((int(__thiscall*)(FEWidget*))((void**)_FEFloatOption_vtable)[FEWIDGET_VTABLE_DRAW])(Option);
}

// Window mode changed (DALOptions::SetInt, IncrementInt)
void UpdateBrightnessOption()
{
	if (BrightnessOption) BrightnessOption_Draw(BrightnessOption);
}

void SetupBrightnessOption(FEWidget* Option)
{
	if (!Option || *(void**)Option != (void*)_FEFloatOption_vtable) return;

	if (!BrightnessOptionVtable[0])
	{
		memcpy(BrightnessOptionVtable, (void*)_FEFloatOption_vtable, sizeof(BrightnessOptionVtable));
		BrightnessOptionVtable[FEWIDGET_VTABLE_DESTRUCTOR] = BrightnessOption_Destructor;
		BrightnessOptionVtable[FEWIDGET_VTABLE_ENABLE] = BrightnessOption_Enable;
		BrightnessOptionVtable[FEWIDGET_VTABLE_DRAW] = BrightnessOption_Draw;
	}

	*(void**)Option = BrightnessOptionVtable;
	BrightnessOption = Option;
	BrightnessOption_Draw(Option);
}

// 0x56CEE8 (FEOptionsStateManager::SetupPCVideoBasic, AddDalOption brightness)
// Add the console options PC doesn't have after PC's ones (performance, resolution, brightness on every platform's PC video screen).
// No platform lists them (the console video screen is empty on PS3, Wii and arcade), so they go in DAL order: screen scale, screen position X and Y, time of day, widescreen.
// Sliders move by 1% of their range. Each one can be hidden in [VideoOptions].
void __fastcall SetupPCVideoBasic_AddDalOption_Hook(FeOptionsScreen* OptionsScreen, void*, int ValueID)
{
	if (VideoOptionBrightness)
	{
		LastDalOption = nullptr;
		hb_SetupPCVideoBasic_AddDalOption.fun(OptionsScreen, ValueID);
		SetupBrightnessOption(LastDalOption);
	}
	if (VideoOptionScreenScale) AddFloatDalOption(OptionsScreen, DAL_OPTIONS_FE_SCALE, "OPTION_VIDEO_SCREEN_SCALE", SCREEN_SCALE_MIN, SCREEN_SCALE_MAX, (SCREEN_SCALE_MAX - SCREEN_SCALE_MIN) / 100.0f);
	if (VideoOptionScreenPositionX) AddFloatDalOption(OptionsScreen, DAL_OPTIONS_SCREEN_OFFSET_X, "OPTION_VIDEO_SCREEN_X", SCREEN_OFFSET_MIN, SCREEN_OFFSET_MAX, (SCREEN_OFFSET_MAX - SCREEN_OFFSET_MIN) / 100.0f);
	if (VideoOptionScreenPositionY) AddFloatDalOption(OptionsScreen, DAL_OPTIONS_SCREEN_OFFSET_Y, "OPTION_VIDEO_SCREEN_Y", SCREEN_OFFSET_MIN, SCREEN_OFFSET_MAX, (SCREEN_OFFSET_MAX - SCREEN_OFFSET_MIN) / 100.0f);
	if (VideoOptionTimeOfDay)
	{
		// FeOptionsScreen::AddDalOption's slider, with [TimeOfDay] OptionMin, OptionMax and OptionStep (the game's is 0 - 1 by 0.1)
		static Hash TimeOfDayLabel = TIME_OF_DAY_FE_LABEL;
		ScrollOption* Scroll;
		FEFloatOption* Option = AddFloatDalOption(OptionsScreen, DAL_OPTIONS_TIME_OF_DAY, &TimeOfDayLabel, TimeOfDayValues.OptionMin, TimeOfDayValues.OptionMax, TimeOfDayValues.OptionStep, &Scroll);
		if (Option && TimeOfDayPreview) SetupTimeOfDayOption(OptionsScreen, (FEWidget*)Option, Scroll);
	}
	if (VideoOptionWidescreen && FixHUD != FIXHUD_FORCE) hb_SetupPCVideoBasic_AddDalOption.fun(OptionsScreen, DAL_OPTIONS_WIDESCREEN); // FixHUD = 2 keeps it on
}

// 0x571103 (FEOptionsStateManager::HandleScreenConstructed, audio options: AddDalOption EA Trax)
void __fastcall AudioOptions_AddDalOption_Hook(FeOptionsScreen* OptionsScreen, void*, int ValueID)
{
	hb_AudioOptions_AddDalOption.fun(OptionsScreen, ValueID);

	const Hash Values[2] = { LANGHASH_COMMON_OFF, LANGHASH_COMMON_ON };
	AddListDalOptionHashes(OptionsScreen, DAL_COMPOSED_MUSIC, "OPTION_AUDIO_COMPOSED_MUSIC", Values, 2);
}

// 0x5711D9 (FEOptionsStateManager::HandleScreenConstructed, Interface options)
void __fastcall InterfaceOptions_AddDalOption_Hook(FeOptionsScreen* OptionsScreen, void*, int ValueID)
{
	if (*(int*)_GameFlowManagerState == GAMEFLOW_STATE_IN_FRONTEND) AddListDalOption(OptionsScreen, DAL_LANGUAGE, LANGUAGE_OPTION_LABEL, nullptr, 0); // FEListOption_UpdateText_Hook has the values
	hb_InterfaceOptions_AddDalOption.fun(OptionsScreen, ValueID);
}

// --- License agreement
static std::wstring LicenseAgreement; // Read when the option is picked

// 0x5712FF, 0x53445B: for the terms of service option only
bool __cdecl OnlineOptions_IsOnline_Hook()
{
	return hb_OnlineOptions_IsOnline.fun() || !GetLicenseAgreement().empty();
}

// 0x534479: no need to ask the server if there is a file
void __fastcall OnlineOptions_GetTOSText_Hook(void* OnlineDB, void*, void* Notify)
{
	LicenseAgreement = GetLicenseAgreement();
	if (LicenseAgreement.empty()) hb_OnlineOptions_GetTOSText.fun(OnlineDB, Notify);
}

// 0x534482, right after it: the dialog that waits for the server's text
void __fastcall OnlineOptions_ShowDialog_Hook(FEOptionsStateManager* StateManager, void*, int State)
{
	if (LicenseAgreement.empty())
	{
		hb_OnlineOptions_ShowDialog.fun(StateManager, State);
		return;
	}

	if (StateManager->TOSText) GameFree(StateManager->TOSText);
	size_t Length = min(LicenseAgreement.size(), (size_t)FEOPTIONS_TOS_MAXLENGTH - 1);
	StateManager->TOSText = (wchar_t*)GameMalloc((Length + 1) * sizeof(wchar_t));
	memcpy(StateManager->TOSText, LicenseAgreement.c_str(), Length * sizeof(wchar_t));
	StateManager->TOSText[Length] = 0;
	LicenseAgreement.clear();
	FEStateManager_Push(StateManager, FEOPTIONS_TOS_PACKAGE, FEOPTIONS_STATE_TOS);
}
