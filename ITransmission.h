#pragma once

#include "Defines.h"
#include "UTLCOMIUnknown.h"

struct ITransmission : UTLCOMIUnknown
{
	int GetGear() { return VCall<int>(this, 1); } // 0 = reverse, 2 = first
	bool Shift(int Gear) { return VCall<bool, int>(this, 3, Gear); }
};

#define ITransmission_IHandle ADDR(0x4020E0)     // PC: ITransmission::IHandle
