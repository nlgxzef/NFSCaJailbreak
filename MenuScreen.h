#pragma once

#include "Defines.h"
#include "FEObject.h"
#include "PostRaceResultsScreen.h"

// FE screens (PS3 symbols, PC and Arcade layout: MenuScreen is 0x28 bytes)
struct MenuScreen
{
	void* vtable;
	bool mPlaySound;
	unsigned int mDirectionForNextSound;
	const char* PackageFilename;
	BYTE ConstructData[0xC]; // ScreenConstructorData
	bool IsGarageScreen;
	int mCancelButtonSystemSetting;
	void* pStringRandomizer; // FEStringRandomizer*
};

#define MENUSCREEN_NORANDOMIZER_JNZ ADDR(0x55919C) + 1 // MenuScreen::MenuScreen: leaves pStringRandomizer unset in Asian regions, its users crash then

inline void(__thiscall* MenuScreen_NotificationMessage)(FePostRaceResults* Screen, Hash Message, void* Object, unsigned int Param1, unsigned int Param2) = (void(__thiscall*)(FePostRaceResults*, Hash, void*, unsigned int, unsigned int))ADDR(0x54AA20);

inline int(__thiscall* MenuScreen_BaseNotifySound)(void* MenuScreen, unsigned int Message, FEObject* Object, unsigned int ControllerMask, unsigned int PackagePtr) = (int(__thiscall*)(void*, unsigned int, FEObject*, unsigned int, unsigned int))ADDR(0x530B80);
inline int(__thiscall* MenuScreen_GetSoundTriggerFromFEMsg)(void* MenuScreen, unsigned int Message, int* Index) = (int(__thiscall*)(void*, unsigned int, int*))ADDR(0x530A20); // eMenuSoundTriggers

inline injector::hook_back<decltype(MenuScreen_BaseNotifySound)> hb_MenuScreen_BaseNotifySound;
int __fastcall MenuScreen_BaseNotifySound_Hook(void* MenuScreen, void*, unsigned int Message, FEObject* Object, unsigned int ControllerMask, unsigned int PackagePtr);

// 0x530B80 (MenuScreen::BaseNotifySound, 1 reference)
inline const GameAddress MenuScreen_BaseNotifySound_Calls[] =
{
	0x53B99D,
};
static_assert(sizeof(MenuScreen) == 0x28);
