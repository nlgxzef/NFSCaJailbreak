#pragma once

#include "CameraMover.h"

struct ICETake // Only the start
{
	ICETakeData* pTakeData;
	float fParameter;
};

inline int(__thiscall* ICETake_GetValueInt)(const ICETake* Take, int Index) = (int(__thiscall*)(const ICETake*, int))ADDR(0x45EB60);
