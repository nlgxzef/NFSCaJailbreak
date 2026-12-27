#pragma once

#define MOVIEAUDIOCLOCK_GETTIME_SLOT ADDR(0x8BBBBC) // MovieAudioClock vtable (0x8BBBB0) slot 3: GetTime

inline double(__thiscall* hb_MovieAudioClock_GetTime)(void* Clock) = nullptr;
double __fastcall MovieAudioClock_GetTime_Hook(void* Clock, void*);
