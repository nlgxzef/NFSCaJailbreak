#include "stdafx.h"
#include "Languages.h"
#include "CustomStrings.h"
#include "DebugLog.h"
#include "InGameFunctions.h"
#include "Settings.h"
#include "VideoSettings.h"
#include "FEBootFlowStateManager.h"
#include "FEOptionsStateManager.h"
#include "MoviePlayer.h"
#include "Helpers.h"
#include "ScreenPrintf.h"
#include "ResourceFiles.h"
#include "ArcadeCareer.h"
#include "PresetCar.h"
#include "GlobalVariables.h"
#include "HookReferences.h"
#include "FEObject.h"
#include "LanguageSelectScreen.h"
#include "BuildRegion.h"
#include "VectorScrollerMenu.h"

// 0x5BF0DF: Text is LANG_<Language>_NO_TRANSLATION, which the files don't have for every language
void* __fastcall LanguageSelectScreen_TextOption_Hook(void* Option, void*, const char* Text, int ID, const bool* Unknown1, const bool* Unknown2)
{
	if (FindLanguage(ID)) Text = GetLanguageDisplayName(ID);
	return hb_LanguageSelectScreen_TextOption.fun(Option, nullptr, Text, ID, Unknown1, Unknown2);
}

// 0x5BF10B (LanguageSelectScreen::LanguageSelectScreen): starts on the current language instead of the first one
int __fastcall LanguageSelectScreen_FinishAddingOptions_Hook(void* Menu)
{
	int Result = hb_LanguageSelectScreen_FinishAddingOptions.fun(Menu);
	std::vector<int> IDs = GetAvailableLanguages();
	auto Current = std::find(IDs.begin(), IDs.end(), GetCurrentLanguage());
	if (Current != IDs.end() && Current != IDs.begin()) VectorScrollerMenu_SetInitialOption(Menu, (int)(Current - IDs.begin()));
	return Result;
}

// 0x5BF059: the options are added after this, one for each language with an OPTION_<number> object
MenuScreen* __fastcall LanguageSelectScreen_VectorScrollerMenu_Hook(MenuScreen* Screen, void*, void* ConstructData, const int* ScrollType, const float* Spacing)
{
	MenuScreen* Result = hb_LanguageSelectScreen_VectorScrollerMenu.fun(Screen, ConstructData, ScrollType, Spacing);

	int NumLanguages = 0;
	int NumIDs = injector::ReadMemory<BYTE>(LANGUAGESELECTSCREEN_NUMLANGUAGES, true);
	for (int i = 0; i < NumIDs; i++)
	{
		if (BuildRegion_IsLanguageAvailable_Hook(i)) NumLanguages++;
	}
	int NumOptions = CloneNumberedFEObjects(Screen->PackageFilename, LANGUAGESELECTSCREEN_OPTION_PREFIX, NumLanguages);
	DebugLog("LanguageSelect: %d languages, %d options", NumLanguages, NumOptions);
	return Result;
}
