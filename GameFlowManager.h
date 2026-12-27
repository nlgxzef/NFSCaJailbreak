#pragma once

inline void(__thiscall* GameFlowManager_LoadFrontend)(void* GameFlowManager) = (void(__thiscall*)(void*))ADDR(0x648800);

void GameFlowManager_SetState_Stub();

// TheGameFlowManager.CurrentGameFlowState writes (GameFlowManager::SetState, inlined): 10 byte "mov [state], imm32" unless noted
inline const GameAddress GameFlowManager_SetState_Sites[] =
{
	0x6412C8, // 3
	0x650F61, // 7
	0x651BF1, // 6, a jz follows
	0x6531EA, // 8
	0x653745, // 1
	0x6569CE, // 5
	0x656C41, // 4
	0x656EB4, // 5
	0x656F5C, // 6 byte "mov [state], edi"
};
