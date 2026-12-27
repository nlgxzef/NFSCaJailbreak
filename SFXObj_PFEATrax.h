#pragma once

#include "Defines.h"

struct SFXObj_PFEATrax // PS3 names, same offsets in the arcade
{
	BYTE Unknown0[0x24C];
	int m_PFState; // ePFSTATE, a transition's states in the upper bits (0xFFFFF00), 0x40 busy
};
static_assert(offsetof(SFXObj_PFEATrax, m_PFState) == 0x24C, "SFXObj_PFEATrax::m_PFState");

inline char(__thiscall* SFXObj_PFEATrax_SetPFSTATE)(void* PFEATrax, int State) = (char(__thiscall*)(void*, int))ADDR(0x4F8360);

inline injector::hook_back<char(__thiscall*)(void* PFEATrax)> hb_SFXObj_PFEATrax_RefreshAndSetPFSTATE;
char __fastcall SFXObj_PFEATrax_RefreshAndSetPFSTATE_Hook(void* PFEATrax, void*);

// SFXObj_PFEATrax::RefreshAndSetPFSTATE (0x4F8780)
constexpr GameAddress SFXObj_PFEATrax_RefreshAndSetPFSTATE_Calls[] = { 0x4F892B, 0x4F96F4, 0x4F994B, 0x50D423 };
