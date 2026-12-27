#pragma once

#include "Defines.h"

// CARP::Trigger, no PS3 member names
struct WTrigger
{
	BYTE Unknown0[0x30];
	float Position[3]; // GTrigger::GetPosition
	BYTE Unknown3C[4];
};

inline void(__thiscall* WTrigger_Disable)(WTrigger* Trigger) = (void(__thiscall*)(WTrigger*))ADDR(0x775510); // Clears the enabled flag

inline void(__thiscall* WTrigger_Enable)(WTrigger* Trigger) = (void(__thiscall*)(WTrigger*))ADDR(0x775500); // Sets the enabled flag
