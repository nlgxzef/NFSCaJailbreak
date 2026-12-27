#pragma once

#include "InGameFunctions.h"
#include "FEManager.h"
#include "FeOptionsScreen.h"
#include "Defines.h"
#include "FEStateManager.h"
#include "FEWidget.h"

// FEOptionsStateManager::HandleScreenConstructed (0x571000) audio options: the audio mode (DAL 5055) is left out in game (this[2] == 1), PC too
#define FEOPTIONS_AUDIOMODE_INGAME_JZ ADDR(0x57110C) // jz 0x571129 (2 bytes)

inline injector::hook_back<decltype(FeOptionsScreen_AddDalOption)> hb_SetupPCVideoBasic_AddResolution;
void __fastcall SetupPCVideoBasic_AddResolution_Hook(FeOptionsScreen* OptionsScreen, void*, int ValueID);
inline injector::hook_back<decltype(FeOptionsScreen_AddOption)> hb_AddDalOption_AddOption;
ScrollOption* __fastcall AddDalOption_AddOption_Hook(FeOptionsScreen* OptionsScreen, void*, Hash OptionName, FEWidget* Option);

// [Display] TimeOfDayPreview: while the Time of Day slider is highlighted in game, the pause blur and the options screen's dark background go away
void UpdateTimeOfDayPreview();
bool IsTimeOfDayPreviewOn();
void UpdateBrightnessOption();
extern FEWidget* LastDalOption; // The option FeOptionsScreen::AddDalOption made last (needs the AddOption hook)
inline injector::hook_back<decltype(FeOptionsScreen_AddDalOption)> hb_SetupPCVideoBasic_AddDalOption;
void __fastcall SetupPCVideoBasic_AddDalOption_Hook(FeOptionsScreen* OptionsScreen, void*, int ValueID);

// --- Audio options: Composed Music ([Audio] PCRaceMusic = 2), after EA Trax (DAL_OPTIONS_EA_TRAX_MODE)
#define AUDIOOPTIONS_ADDEATRAX ADDR(0x571103)
#define LANGHASH_COMMON_OFF 0x70DFE5C2
#define LANGHASH_COMMON_ON 0x417B2604
inline injector::hook_back<decltype(FeOptionsScreen_AddDalOption)> hb_AudioOptions_AddDalOption;
void __fastcall AudioOptions_AddDalOption_Hook(FeOptionsScreen* OptionsScreen, void*, int ValueID);

// --- Interface options: the language ([InterfaceOptions] Language), before the first one (DAL_OPTIONS_GAUGES_ON)
#define INTERFACEOPTIONS_ADDFIRSTOPTION ADDR(0x5711D9)
#define LANGUAGE_OPTION_LABEL "SELECT_LANGUAGE" // In every language's _FRONTEND.BIN
inline injector::hook_back<decltype(FeOptionsScreen_AddDalOption)> hb_InterfaceOptions_AddDalOption;
void __fastcall InterfaceOptions_AddDalOption_Hook(FeOptionsScreen* OptionsScreen, void*, int ValueID);

// --- Online options: the terms of service. The game asks EA's servers for them, waits in a dialog and shows FEOnlineTOS.fng when they come.
// The license agreement file of the language (LANGUAGES\<Language>.ini) is shown instead, offline too.
struct FEOptionsStateManager : FEStateManager
{
	BYTE pad[0x20]; // ITosOnlineNotifyFrontend and others
	wchar_t* TOSText; // Freed by the game when the screen closes
};
static_assert(offsetof(FEOptionsStateManager, TOSText) == 0xE4);

#define FEOPTIONS_STATE_TOS 23
#define FEOPTIONS_TOS_PACKAGE "FEOnlineTOS.fng"
#define FEOPTIONS_TOS_MAXLENGTH 0x20000 // Characters, the size the game uses
#define ONLINEOPTIONS_ISONLINE ADDR(0x5712FF) // FEOptionsStateManager::HandleScreenConstructed: the option is disabled offline
#define ONLINEOPTIONS_ACCEPT_ISONLINE ADDR(0x53445B) // FEOptionsStateManager::HandlePadAccept
#define ONLINEOPTIONS_ACCEPT_GETTOSTEXT ADDR(0x534479) // OnlineDB::GetTOSText (0x4878D0)
#define ONLINEOPTIONS_ACCEPT_SHOWDIALOG ADDR(0x534482) // FEStateManager::ShowDialog (0x527810)
inline injector::hook_back<bool(__cdecl*)()> hb_OnlineOptions_IsOnline;
bool __cdecl OnlineOptions_IsOnline_Hook();
inline injector::hook_back<void(__thiscall*)(void* OnlineDB, void* Notify)> hb_OnlineOptions_GetTOSText;
void __fastcall OnlineOptions_GetTOSText_Hook(void* OnlineDB, void*, void* Notify);
inline injector::hook_back<void(__thiscall*)(FEOptionsStateManager* StateManager, int State)> hb_OnlineOptions_ShowDialog;
void __fastcall OnlineOptions_ShowDialog_Hook(FEOptionsStateManager* StateManager, void*, int State);
