#include "stdafx.h"
#include "FEOption.h"
#include "CustomStrings.h"
#include "VideoSettings.h"
#include "Languages.h"
#include "FEBootFlowStateManager.h"

// 0x5367B0 (screen resolution option, update value text)
// GVR showed a fixed string per index (DAL 4011), print the size instead.
int __fastcall ScreenResOption_UpdateText_Hook(FEWidget* Option, void*)
{
	int Width, Height;
	GetScreenSize_Hook(&Width, &Height);
	int Index = *(int*)_g_RacingResolution;
	if (Index == SCREENMODE_DESKTOP) FEPrintf(NULL, Option->m_pData, GetCustomString("OPTION_VIDEO_DESKTOP_RESOLUTION"), Width, Height);
	else if (Index == CustomScreenModeIndex) FEPrintf(NULL, Option->m_pData, GetCustomString("OPTION_VIDEO_CUSTOM_RESOLUTION"), Width, Height);
	else FEPrintf(NULL, Option->m_pData, "%d x %d", Width, Height);
	return 0;
}

// 0x5222C0 (slider, get percent)
// It showed 0% for every value up to 0, sliders with a negative minimum (screen position) showed 0% for their lower half.
int __fastcall Slider_GetPercent_Hook(cSlider* Slider)
{
	float& Max = Slider->fMaxValue;
	float& Min = Slider->fMinValue;
	float Range = Max - Min;
	if (Range == 0.0f)
	{
		Max = 1.0f;
		Min = 0.0f;
		Range = 1.0f;
	}

	double Percent = 0.0;
	if (Slider->fCurValue > Min) Percent = (Slider->fCurValue - Min) / Range * 100.0 - 0.5;
	return (int)ceil(Percent);
}

const char* WindowModeKeys[WINDOWMODE_COUNT] = { "OPTION_VIDEO_FULLSCREEN", "OPTION_VIDEO_BORDERLESS", "OPTION_VIDEO_BORDER", "OPTION_VIDEO_RESIZABLE_BORDER", "OPTION_VIDEO_BORDERLESS_FULLSCREEN", "OPTION_VIDEO_BORDERLESS_FULLSCREEN_STRETCHED" };

// 0x8BCBE0 (list option vtable, UpdateText 0x53E9E0)
// List options set a language hash on their value text, which is looked up later without GetLocalizedString. Print the window mode name instead.
void __fastcall FEListOption_UpdateText_Hook(FEListOption* Option)
{
	if (Option->ValueID == DAL_WINDOW_MODE && WindowMode >= 0 && WindowMode < WINDOWMODE_COUNT)
	{
		FEPrintfObject(Option->m_pData, "%s", GetCustomString(WindowModeKeys[WindowMode]));
		return;
	}

	if (Option->ValueID == DAL_LANGUAGE)
	{
		FEPrintfObject(Option->m_pData, "%s", GetLanguageDisplayName(GetCurrentLanguage()));
		return;
	}

	hb_FEListOption_UpdateText.fun(Option);
}
