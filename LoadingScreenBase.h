#pragma once

#include "InGameFunctions.h"

#define PVEHICLE_LAYOUT_TIER 44 // Attrib pvehicle layout: tier (1-3)
inline unsigned int(__cdecl* bRandom)(int Range) = (unsigned int(__cdecl*)(int))ADDR(0x454560);

inline void(__thiscall* LoadingScreenBase_Destructor)(void* LoadingScreen) = (void(__thiscall*)(void*))ADDR(0x58DFF0);

inline injector::hook_back<decltype(LoadingScreenBase_Destructor)> hb_LoadingScreenBase_Destructor;
void __fastcall LoadingScreenBase_Destructor_Hook(void* LoadingScreen);

// --- Loading screens ([Display] LoadingScreens, _wide by the widescreen option) ---

#define _LoadingScreenPackageName ADDR(0xA0B2D8) // char[64], GetLoadingScreenPackageName (0x522B40)
#define LOADINGSCREENPACKAGENAME_SIZE 64
#define _GameTipInfoTable ADDR(0x9D2F48) // GameTipInfo[35], as PC's FELoadingScreenSelector table
#define NUM_GAME_TIPS 35
#define GAME_TIP_NONE 5 // Plain loading screen (PC: Loading.fng)
#define GAME_TIP_CONTROLLER_CONFIG 34 // Never picked at random
#define LS_LOADING_GAME_FROM_FE 1 // eLoadingScreenDirection
#define ELOADINGSCREENON_PICKTIP_CALL ADDR(0x61FE05) // ELoadingScreenOn: sub_57C790(direction), GVR's stub of PC's FELoadingScreenSelector::WhatLoadingScreenShouldIUseToday (random 5 or 6)
#define GVRLOADINGSCREEN_WIDE_CHECK ADDR(0x522C7C) // GvrSelectLoadingScreenPackage: "_wide" with the cabinet's -width 1280 or more (bl = 0 here)
#define GVRLOADINGSCREEN_WIDE ADDR(0x522C95) // mov bl, 1: "_wide"
#define GVRLOADINGSCREEN_NARROW ADDR(0x522C9E)
#define GVRLOADINGBAR_WIDE_CHECK ADDR(0x6CC44C) // GVRLoadingBar_Create: the bar's place on the _wide boot screens
#define GVRLOADINGBAR_WIDE ADDR(0x6CC469)
#define GVRLOADINGBAR_NARROW ADDR(0x6CC47B)
#define _GvrCabinetWidthArg ADDR(0xB48387) // bool: -width given
#define _GvrCabinetWidth ADDR(0xB4846D) // char[]: -width value
#define UNIQUEBOOTTEXTURES_FILTER_JNZ ADDR(0x5171A8) // Texture pack loader: UNIQUEBOOTTEXTURES only creates the boot pick's two textures (sub_522B50, sub_522B60)
#define UNIQUEBOOTTEXTURES_TYPE_PUSH ADDR(0x65208F) // LoadGlobalData (0x652000): CreateResourceFile("GLOBAL\\UNIQUEBOOTTEXTURES.BIN", RESOURCE_FILE_FRONTEND, ...), push imm8
#define _GvrLoadingScreenTextureName ADDR(0xA0B318) // char[64]: the boot pick's UNIQUEBOOTTEXTURES texture (sub_522B50), "VIEW_wide" and such
#define GVRLOADINGSCREENTEXTURENAME_SIZE 64
#define _GvrLoadingBarIsValid ADDR(0xA78FC4) // bool: set by GVRLoadingBar_Create at boot. While set and GameFlowState is under 3 (patched at 0x6DD83D), eRenderFrame draws only GVR's picture and bar, not the views or the front end
#define _GvrLoadingScreenTexture ADDR(0xA78FB8) // IDirect3DTexture9*: the picture GVRLoadingScreen_Render draws, set once by GVRLoadingBar_Create at boot
#define GVRLOADINGSCREEN_BOOT_RENDER_CALL ADDR(0x6DD1AA) // eInitEnginePlat: the boot picture before the game data loads
#define GVRLOADINGBAR_BOOT_RENDER_CALL ADDR(0x6DD1AF)
#define GVRLOADINGBAR_RENDER_MAIN_CALL ADDR(0x6DD7DC) // eRenderFrame_Main: the bar while a race loads (GameFlowState 4 and up)
#define GVRLOADINGSCREEN_RENDER_CALL ADDR(0x6DD8D8) // eRenderFrame: the picture and the bar while the front end loads (GameFlowState under 3)
#define GVRLOADINGBAR_RENDER_CALL ADDR(0x6DD8DD)
#define LOADINGSCREENBASE_TEXTS ADDR(0x58E11C) // LoadingScreenBase::LoadingScreenBase: mov LoadingScreenFadedOut, dl; then LOADING_TEXT and LOADING_GENERIC_MESSAGE ("GLOBALVR PRESENTS")
enum : DWORD { LOADINGSCREENBASE_TEXTS_SETUP = ADDR(0x58E122) };
enum : DWORD { LOADINGSCREENBASE_TEXTS_DONE = ADDR(0x58E172) };

struct GameTipInfo
{
	const char* Name; // TIP_x: TIP_x_HEADER, TIP_x_DESC and the TIP_x texture
	unsigned int TipLevel; // 2, 4, 8: the career car's tier
	unsigned int Category; // 2 free roam, 4 career, 8 quick race, 0x20+ online
	unsigned int Flags; // 0x100 loading the FE, 0x200 loading a race from the FE, 0x1000 AUTOZONELOGO
};

inline void(__cdecl* GvrSelectLoadingScreenPackage)() = (void(__cdecl*)())ADDR(0x522B70); // Once a launch from InitializeEverything: LoadingScreenPackageName, the boot texture and SHUTDOWN texture names
inline int(__cdecl* GvrLoadingScreen_PickTip)(int Direction) = (int(__cdecl*)(int))ADDR(0x57C790);
inline void(__cdecl* GVRLoadingScreen_Render)() = (void(__cdecl*)())ADDR(0x6CCB10); // The picture (_GvrLoadingScreenTexture), full screen
inline void(__cdecl* GVRLoadingBar_Render)() = (void(__cdecl*)())ADDR(0x6CCE50);

void __cdecl GVRLoadingScreen_Render_Hook();
void __cdecl GVRLoadingBar_Render_Hook();
void LoadingScreenBase_TextsCodeCave();

int __cdecl ELoadingScreenOn_PickTip_Hook(int Direction);

bool __cdecl IsLoadingScreenWide();
