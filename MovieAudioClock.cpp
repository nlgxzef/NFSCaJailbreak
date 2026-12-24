#include "stdafx.h"
#include "MoviePlayer.h"
#include "Languages.h"
#include "ScreenPrintf.h"
#include "DebugLog.h"
#include "Settings.h"
#include "MovieAudioClock.h"

// 0x52B5C0 (MovieAudioClock::GetTime, vtable slot 0x8BBBBC)
// It locks the RenderWare audio system without checking it (PC and PS3 too), which is NULL when the sound is off: report no audio clock (-1) then, as when the audio isn't playing.
double __fastcall MovieAudioClock_GetTime_Hook(void* Clock, void*)
{
	if (!GetSoundSystem()) return -1.0;
	return hb_MovieAudioClock_GetTime(Clock);
}
