#pragma once

// PS3 symbols, same layout on PC and Arcade
struct GTimer
{
	float mStartTime;
	float mTotalTime;
	bool mRunning;
};

inline double(__thiscall* GTimer_GetTime)(GTimer* Timer) = (double(__thiscall*)(GTimer*))ADDR(0x5D3A00); // PC: GTimer::GetTime

inline void(__thiscall* GTimer_Stop)(GTimer* Timer) = (void(__thiscall*)(GTimer*))ADDR(0x5D9F00);
static_assert(sizeof(GTimer) == 0xC);
