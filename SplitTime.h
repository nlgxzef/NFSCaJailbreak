#pragma once

#include "HudElement.h"
#include "IPlayer.h"

// SplitTime (HUD feature 0x10): GVR emptied its Update (vtable 0x8C3E08 slot 1 = nullsub 0x698950). PC: 0x5DBBB0, StartNewMode: arcade 0x5792F0, PC 0x5D4690.
struct SplitTime : HudElement
{
	int mLastLap;   // DAL racer lap count when the last split was shown
	int mLastSplit; // Index of the last split shown, -1 = none
};

#define SPLITTIME_VTABLE_UPDATE (ADDR(0x8C3E08) + 4)

void __fastcall SplitTime_Update(SplitTime* Element, void*, IPlayer* Player);

// FEngHud::SetHudFeatures (0x580F40, PC 0x5DC960) toggles each element whose feature changed; GVR's skips SplitTime (0x10, per player in 0xA0B65C),
// so the element never got the feature and FEngHud::Update (0x58D8E0) never updated it. Calls: HideAll 0x58D8D4, Update 0x58D902, ctor 0x58EBC4, 0x58EBCD.
#define SPLITTIME_ELEMENTS ADDR(0xA0B65C) // SplitTime*[2]
