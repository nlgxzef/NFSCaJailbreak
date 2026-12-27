#pragma once

#include "IPlayer.h"

#define TIMEEXTENSION_TIMEBONUS_PRIORITY (ADDR(0x58955C) + 1) // push 3: RequestTimeExtensionMessage's TIME BONUS flasher priority
#define TIMEEXTENSION_CHECKPOINT_PRIORITY (ADDR(0x58964E) + 1) // push 2: its NEXT CHECKPOINT flasher priority

#define TIMEEXTENSION_RACETIME_CALL ADDR(0x5895B6)
inline void(__stdcall* TimeExtension_RequestTimeExtensionMessage)(IPlayer* Player, float Seconds) = (void(__stdcall*)(IPlayer*, float))ADDR(0x5894B0);

bool __fastcall TimeExtension_GetRaceTime_Hook(void* DALManager, void*, int ValueID, float* Value, int Arg1, int Arg2, int Arg3);

// [HUD] PCHUDHurryTimer: TimeExtension::Update (0x580520) flashes HURRY with DAL 1008 between 0 and 10 seconds (EA's time left in races with a time limit).
// In Arcade Career races its feature (0x2000000) is off and DAL 1008 is the time elapsed: the feature goes on (DetermineHudFeatures hook), its call reads GVR's time left.
#define TIMEEXTENSION_UPDATE_RACETIME_CALL ADDR(0x5804E4)
bool __fastcall TimeExtension_Update_GetRaceTime_Hook(void* DALManager, void*, int ValueID, float* Value, int Arg1, int Arg2, int Arg3);
