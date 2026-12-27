#include "stdafx.h"
#include "DALOptions.h"
#include "Settings.h"
#include "VideoSettings.h"
#include "FEOptionsStateManager.h"
#include "DALIDs.h"
#include "Languages.h"
#include "FEBootFlowStateManager.h"
#include "EAXSound.h"

bool __fastcall DALOptions_GetInt_Hook(void* DALOptions, void*, int ID, int* Value, int Arg1, int Arg2, int Arg3)
{
	if (ID == DAL_WINDOW_MODE)
	{
		*Value = WindowMode;
		return true;
	}
	if (ID == DAL_LANGUAGE)
	{
		*Value = GetCurrentLanguage();
		return true;
	}
	if (ID == DAL_COMPOSED_MUSIC)
	{
		*Value = GetComposedMusic();
		return true;
	}
	return hb_DALOptions_GetInt.fun(DALOptions, ID, Value, Arg1, Arg2, Arg3);
}

bool __fastcall DALOptions_GetDefaultInt_Hook(void* DALOptions, void*, int ID, int* Value, int Arg1, int Arg2, int Arg3)
{
	if (ID == DAL_WINDOW_MODE)
	{
		*Value = WINDOWMODE_FULLSCREEN;
		return true;
	}
	if (ID == DAL_LANGUAGE)
	{
		*Value = GetCurrentLanguage(); // It has no default
		return true;
	}
	if (ID == DAL_COMPOSED_MUSIC)
	{
		*Value = 1;
		return true;
	}
	return hb_DALOptions_GetDefaultInt.fun(DALOptions, ID, Value, Arg1, Arg2, Arg3);
}

// The language option's change. The game sets the language's default speed units too, the player's stay here.
static void ChangeLanguage(void* DALOptions, int Language)
{
	int SpeedUnits = 0;
	bool HasSpeedUnits = hb_DALOptions_GetInt.fun(DALOptions, DAL_OPTIONS_SPEEDO_UNITS, &SpeedUnits, -1, -1, -1);
	SetAndSaveLanguage(Language);
	if (HasSpeedUnits) hb_DALOptions_SetInt.fun(DALOptions, DAL_OPTIONS_SPEEDO_UNITS, SpeedUnits, -1, -1, -1);
}

void DALOptions_InstallIntHooks()
{
	if (hb_DALOptions_GetInt.fun) return;
	hb_DALOptions_GetInt.fun = injector::ReadMemory<decltype(hb_DALOptions_GetInt.fun)>(ADDR(0x8B10E4), true);
	injector::WriteMemory<void*>(ADDR(0x8B10E4), DALOptions_GetInt_Hook, true); // DALOptions vtable
	hb_DALOptions_SetInt.fun = injector::ReadMemory<decltype(hb_DALOptions_SetInt.fun)>(ADDR(0x8B10E8), true);
	injector::WriteMemory<void*>(ADDR(0x8B10E8), DALOptions_SetInt_Hook, true);
	hb_DALOptions_IncrementInt.fun = injector::ReadMemory<decltype(hb_DALOptions_IncrementInt.fun)>(ADDR(0x8B10EC), true);
	injector::WriteMemory<void*>(ADDR(0x8B10EC), DALOptions_IncrementInt_Hook, true);
	hb_DALOptions_GetDefaultInt.fun = injector::ReadMemory<decltype(hb_DALOptions_GetDefaultInt.fun)>(ADDR(0x8B10FC), true);
	injector::WriteMemory<void*>(ADDR(0x8B10FC), DALOptions_GetDefaultInt_Hook, true);
	hb_FEListOption_UpdateText.fun = injector::ReadMemory<decltype(hb_FEListOption_UpdateText.fun)>(ADDR(0x8BCBE0), true);
	injector::WriteMemory<void*>(ADDR(0x8BCBE0), FEListOption_UpdateText_Hook, true); // List option vtable, the values' names
}

// 0x47D7E0 (DALOptions::IncScreenRes)
bool __stdcall IncScreenRes_Hook(int Amount)
{
	int Count = (int)ScreenModes.size();
	if (Count == 0) return true;

	int Index = (*(int*)_g_RacingResolution + Amount) % Count;
	if (Index < 0) Index += Count;
	*(int*)_g_RacingResolution = Index;
	return true;
}

// 0x8B10E8 (DALOptions::SetInt, vtable)
// GVR removed the registry save (case 5066 is a nullsub), save every video setting change like PC does on apply and on back.
bool __fastcall DALOptions_SetInt_Hook(void* DALOptions, void*, int ID, int Value, int Arg1, int Arg2, int Arg3)
{
	if (ID == DAL_WINDOW_MODE)
	{
		SetWindowMode(Value);
		SaveVideoSettings();
		UpdateBrightnessOption();
		return true;
	}

	if (ID == DAL_LANGUAGE)
	{
		ChangeLanguage(DALOptions, Value);
		return true;
	}

	if (ID == DAL_COMPOSED_MUSIC)
	{
		SetComposedMusic(Value != 0);
		return true;
	}

	bool Result = hb_DALOptions_SetInt.fun(DALOptions, ID, Value, Arg1, Arg2, Arg3);
	if (Result && BetterVideoOptions && IsVideoSettingID(ID)) SaveVideoSettings();
	return Result;
}

// 0x8B10EC (DALOptions::IncrementInt, vtable)
bool __fastcall DALOptions_IncrementInt_Hook(void* DALOptions, void*, int ID, int Amount, int Arg1, int Arg2, int Arg3)
{
	if (ID == DAL_WINDOW_MODE)
	{
		SetWindowMode(WindowMode + Amount);
		SaveVideoSettings();
		UpdateBrightnessOption();
		return true;
	}

	if (ID == DAL_LANGUAGE)
	{
		ChangeLanguage(DALOptions, GetNextLanguage(GetCurrentLanguage(), Amount));
		return true;
	}

	if (ID == DAL_COMPOSED_MUSIC)
	{
		if (Amount % 2) SetComposedMusic(!GetComposedMusic());
		return true;
	}

	bool Result = hb_DALOptions_IncrementInt.fun(DALOptions, ID, Amount, Arg1, Arg2, Arg3);
	if (Result && BetterVideoOptions && IsVideoSettingID(ID)) SaveVideoSettings();
	return Result;
}

// 0x47D060 (DALOptions::GetWidescreen, DAL 5054)
// GVR made it always return false, so the HUD never ran its WIDESCREEN_MODEHUD scripts. Read the profile option like PC (DALOptions::SetWidescreen writes it).
bool __stdcall DALOptions_GetWidescreen_Hook(int* Value)
{
	*Value = IsWidescreen();
	return true;
}

// 0x8B10D4 (DALOptions::GetFloat, vtable)
bool __fastcall DALOptions_GetFloat_Hook(void* DALOptions, void*, int ID, float* Value, int Arg1, int Arg2, int Arg3)
{
	if (ID == DAL_OPTIONS_TIME_OF_DAY)
	{
		float* TimeOfDay = GetCurrentTimeOfDay();
		*Value = TimeOfDay ? *TimeOfDay : TIME_OF_DAY_DEFAULT;
		return true;
	}

	return hb_DALOptions_GetFloat.fun(DALOptions, ID, Value, Arg1, Arg2, Arg3);
}

// 0x8B10D8 (DALOptions::SetFloat, vtable)
bool __fastcall DALOptions_SetFloat_Hook(void* DALOptions, void*, int ID, float Value, int Arg1, int Arg2, int Arg3)
{
	if (ID == DAL_OPTIONS_TIME_OF_DAY)
	{
		float* TimeOfDay = GetCurrentTimeOfDay();
		if (TimeOfDay) *TimeOfDay = Value;
		return true;
	}

	return hb_DALOptions_SetFloat.fun(DALOptions, ID, Value, Arg1, Arg2, Arg3);
}

// 0x8B1100 (DALOptions::GetDefaultFloat, vtable)
bool __fastcall DALOptions_GetDefaultFloat_Hook(void* DALOptions, void*, int ID, float* Value, int Arg1, int Arg2, int Arg3)
{
	if (ID == DAL_OPTIONS_TIME_OF_DAY)
	{
		*Value = TIME_OF_DAY_DEFAULT;
		return true;
	}

	return hb_DALOptions_GetDefaultFloat.fun(DALOptions, ID, Value, Arg1, Arg2, Arg3);
}
