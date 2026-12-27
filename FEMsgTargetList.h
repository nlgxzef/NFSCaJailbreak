#pragma once

#include "Defines.h"

struct FEObject;

struct FEMsgTargetList
{
	Hash MsgID;
	unsigned int Alloc;
	unsigned int Count;
	FEObject** pTargets;
};

inline void(__thiscall* FEMsgTargetList_Allocate)(FEMsgTargetList* List, unsigned int NewAlloc) = (void(__thiscall*)(FEMsgTargetList*, unsigned int))ADDR(0x593530); // Keeps the targets
