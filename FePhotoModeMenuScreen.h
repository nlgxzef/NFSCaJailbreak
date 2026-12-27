#pragma once

#include "Defines.h"
#include "MenuScreen.h"

struct SelectCarCameraMover;

#define FEPHOTOMODEMENUSCREEN_DTOR_CALL ADDR(0x56B943) // scalar deleting destructor: call 0x563B40

#define _FePhotoModeMenuScreen_sInstance ADDR(0xA0B2B0) // FePhotoModeMenuScreen*

// PS3 symbols, Arcade layout (PS3 has mActionQ before mpCameraMover)
struct FePhotoModeMenuScreen
{
	BYTE MenuScreen[0x28];
	SelectCarCameraMover* mpCameraMover; // NULL in the front end
	int mViewID;
};

static_assert(offsetof(FePhotoModeMenuScreen, mpCameraMover) == 40);

inline injector::hook_back<void(__thiscall*)(FePhotoModeMenuScreen* Screen)> hb_FePhotoModeMenuScreen_Destructor;
void __fastcall FePhotoModeMenuScreen_Destructor_Hook(FePhotoModeMenuScreen* Screen);
