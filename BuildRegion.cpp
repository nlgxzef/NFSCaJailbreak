#include "stdafx.h"
#include "ResourceFiles.h"
#include "Languages.h"
#include "ArcadeCareer.h"
#include "PresetCar.h"
#include "GlobalVariables.h"
#include "Settings.h"
#include "DebugLog.h"
#include "HookReferences.h"
#include "FEObject.h"
#include "InGameFunctions.h"
#include "FESplashScreen.h"
#include "BuildRegion.h"

// --- Language select at boot
// 0x5333A5
bool __cdecl BuildRegion_ShowLanguageSelect_Hook()
{
	return true;
}

// 0x5BF073: every language the game has files for
bool __cdecl BuildRegion_IsLanguageAvailable_Hook(int Language)
{
	if (LoadAnyLanguage || LanguageFormats) return IsLanguageAvailable(Language); // Languages_Install

	LanguageInfo* Info = GetLanguageInfo(Language);
	if (!Info || Info->Language != Language) return false;
	if (Language == eLANGUAGE_ENGLISH) return true; // The game can't run without it
	for (const char* FileName : { Info->GlobalFile, Info->FrontEndFile, Info->InGameFile })
	{
		if (!FileName || !bFileExists(FileName)) return false;
	}
	return true;
}
