#pragma once

#include "InGameFunctions.h"

// Each option sets its flag, its value is a string (24 characters each)
#define _ArgManager_eaforcefeedback ADDR(0xB483AE) // bool, EZ Wheel Wrapper (0x6E0290) only looks for the wheel's force feedback axes with it
#define _ArgManager_beacons ADDR(0xB483B6)         // bool
#define _ArgManager_beacons_Value ADDR(0xB488D5)   // char[24], read by PVehicle::Construct (0x696A6F)
#define ROOFBEACON_GVR 1                     // What GVR does without -beacons

inline int(__thiscall* ArgManager_Parse)(void* ArgManager, int argc, char** argv) = (int(__thiscall*)(void*, int, char**))ADDR(0x795FE0); // Parses GVR command line options

inline injector::hook_back<decltype(ArgManager_Parse)> hb_ArgManager_Parse;
int __fastcall ArgManager_Parse_Hook(void* ArgManager, void*, int argc, char** argv);

#define _ArgManager_ForceFE ADDR(0xB48394)  // -forceFE
#define _ArgManager_NoAutoReset ADDR(0xB483A4) // -noautoreset

#define _ArgManager_Width ADDR(0xB48387)    // -width
#define _ArgManager_Windowed ADDR(0xB48389) // -windowed
#define _ArgManager_FullScreen ADDR(0xB4838A) // -fullscreen
#define _ArgManager_Height ADDR(0xB48388)   // -height
#define _ArgManager_WidthValue ADDR(0xB4846D)  // char[], -width value
#define _ArgManager_HeightValue ADDR(0xB48485) // char[], -height value
