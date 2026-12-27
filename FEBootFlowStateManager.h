#pragma once

#include "InGameFunctions.h"

// --- PS3's boot sequence ([Boot] UseConsoleBootSequence) ---
// PS3 (2006-10-12 build) shows loading_boot.fng (the NFS07_LOGO, NFS07_LOGO_SPANISH for Spanish) with BootLoadingScreen right after FEManager::Init,
// while GLOBALB loads; PC and the arcade have no BootLoadingScreen. loading_boot.fng is in GLOBALA, and the next ELoadingScreenOn pops it.
// Boot flow states (FEBootFlowStateManager::HandleStateChange, the same on all three): 0 Attract movie, 1 memory card boot check (FEMemcardStateManager 0),
// 2 FeBlackScreen.fng, 3 PC profile list (FEMemcardStateManager 2), 4 controller check, 5 EA_Bumper(_WS), 6 EAHD_Bumper, 7 skipped, 8 LS_LangSelect.fng,
// 9 PSA_Nikki/PSA_Yumi, 10 splash screen. The platform's own states:
//   PC (PCBootFlowStateManager::AddPlatformStates): 5, 9, 0, 10, 3, 1
//   PS3 (PS3BootFlowStateManager::InitStateList): 5, 6 (VideoResolutionId 2), 9, 0, 10, 1
//   UseConsoleBootSequence: 5, 6 (720 pixels high or more), 9, 0, 10, 3, 1 (PC's profile list stays, the PC profiles and aliases need it)
// PS3 draws it before GLOBALB loads. The arcade can't: eRenderFrame's front end path reads attributes (Attrib::FindCollection from sub_6C5910),
// which only exist once LoadGlobalChunks ran, so it's drawn once right after it.
#define BOOTLOADINGSCREEN_CALL ADDR(0x652AD8) // InitializeEverything: call LoadGlobalChunks (GLOBALB and the extra GLOBAL files), right after the event system setup
#define BOOTFLOW_ADDPLATFORMSTATES_VTABLE ADDR(0x8E81FC) // PCBootFlowStateManager vtable: AddPlatformStates (0x6C9D40), FEBootFlowStateManager vtable +324
#define BOOTFLOW_VTABLE_ADDSTATE 71 // +284: AddState(int State)
#define LOADING_BOOT_PACKAGE "loading_boot.fng"
#define LOADING_BOOT_LOGO 0x1F53AAFD // bStringHash("NFS07_LOGO"): the logo object
#define LANGUAGE_SPANISH 4 // eLanguages

enum FEBootFlowStates
{
	BOOTFLOW_ATTRACT = 0,
	BOOTFLOW_MEMCARD_BOOT = 1,
	BOOTFLOW_BLACK_SCREEN = 2,
	BOOTFLOW_PC_PROFILES = 3,
	BOOTFLOW_CONTROLLER_CHECK = 4,
	BOOTFLOW_EA_BUMPER = 5,
	BOOTFLOW_EAHD_BUMPER = 6,
	BOOTFLOW_LANGUAGE_SELECT = 8,
	BOOTFLOW_PSA = 9,
	BOOTFLOW_SPLASH = 10
};

inline void(__cdecl* LoadGlobalChunks)() = (void(__cdecl*)())ADDR(0x6520F0); // PC: 0x6B6E00
inline void(__cdecl* eRenderFrame)() = (void(__cdecl*)())ADDR(0x6DD820); // PS3: eDisplayFrame
inline int(__cdecl* GetCurrentLanguage)() = (int(__cdecl*)())ADDR(0x5264D0);

void __cdecl BootLoadingScreen_Hook();
