#include "stdafx.h"
#include "FEBootFlowStateManager.h"
#include "ArcadeCareer.h"
#include "GlobalVariables.h"
#include "DebugLog.h"
#include "Settings.h"
#include "ScreenPrintf.h"
#include "LoadingScreenBase.h"
#include "PCBootFlowStateManager.h"

// 0x8E81FC (PCBootFlowStateManager vtable, AddPlatformStates): PS3's states with the EAHD bumper on HD screens, and PC's profile list
// (profiles and aliases are PC's, the console memory card check alone doesn't load them)
void __fastcall PCBootFlowStateManager_AddPlatformStates_Hook(void* BootFlow)
{
	auto AddState = (void(__thiscall*)(void*, int))(*(void***)BootFlow)[BOOTFLOW_VTABLE_ADDSTATE];
	AddState(BootFlow, BOOTFLOW_EA_BUMPER);
	if (*(int*)_BackBufferHeight >= 720) AddState(BootFlow, BOOTFLOW_EAHD_BUMPER);
	AddState(BootFlow, BOOTFLOW_PSA);
	AddState(BootFlow, BOOTFLOW_ATTRACT);
	AddState(BootFlow, BOOTFLOW_SPLASH);
	AddState(BootFlow, BOOTFLOW_PC_PROFILES);
	AddState(BootFlow, BOOTFLOW_MEMCARD_BOOT);
}
