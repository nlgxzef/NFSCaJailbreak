#pragma once

#include "Defines.h"
#include "GRacerInfo.h"
#include "UTLCOMIUnknown.h"

struct IPerpetrator : UTLCOMIUnknown
{
	void SetRacerInfo(GRacerInfo* RacerInfo) { VCall<void, GRacerInfo*>(this, 20, RacerInfo); }
};

#define IPerpetrator_IHandle ADDR(0x403190)      // PC: IPerpetrator::IHandle
