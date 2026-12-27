#pragma once

#include "Languages.h"
#include "MenuScreen.h"

// --- Select screen (LanguageSelectScreen::LanguageSelectScreen, 0x5BF010)
#define LANGUAGESELECTSCREEN_TEXTOPTION ADDR(0x5BF0DF) // TextOption::TextOption(const char* Text, unsigned int Value, const bool&, const bool&)
inline injector::hook_back<void*(__fastcall*)(void* Option, void*, const char* Text, int Language, const bool* Unknown1, const bool* Unknown2)> hb_LanguageSelectScreen_TextOption;
void* __fastcall LanguageSelectScreen_TextOption_Hook(void* Option, void*, const char* Text, int Language, const bool* Unknown1, const bool* Unknown2);

#define LANGUAGESELECTSCREEN_FINISHADDINGOPTIONS ADDR(0x5BF10B) // VectorScrollerMenu::FinishAddingOptions
inline injector::hook_back<int(__thiscall*)(void* Menu)> hb_LanguageSelectScreen_FinishAddingOptions;

int __fastcall LanguageSelectScreen_FinishAddingOptions_Hook(void* Menu);

#define LANGUAGESELECTSCREEN_ISLANGUAGEAVAILABLE ADDR(0x5BF073) // LanguageSelectScreen::LanguageSelectScreen: BuildRegion::IsLanguageAvailable (0x63FD20)
#define LANGUAGESELECTSCREEN_VECTORSCROLLERMENU ADDR(0x5BF059) // LanguageSelectScreen::LanguageSelectScreen: VectorScrollerMenu::VectorScrollerMenu (0x562C30)
#define LANGUAGESELECTSCREEN_NUMLANGUAGES (ADDR(0x5BF100) + 2) // cmp edi, 19 (BYTE), the IDs the screen asks for. Languages_Install raises it.
#define LANGUAGESELECTSCREEN_OPTION_PREFIX "OPTION_" // LS_LangSelect.fng has 12

inline injector::hook_back<MenuScreen*(__thiscall*)(MenuScreen* Screen, void* ConstructData, const int* ScrollType, const float* Spacing)> hb_LanguageSelectScreen_VectorScrollerMenu;
MenuScreen* __fastcall LanguageSelectScreen_VectorScrollerMenu_Hook(MenuScreen* Screen, void*, void* ConstructData, const int* ScrollType, const float* Spacing);
