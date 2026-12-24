#include "stdafx.h"
#include "ArgManager.h"
#include "Settings.h"

// 0x6528AD (InitializeEverything, call ArgManager::Parse)
// ArgManager options are cleared at startup and set from the command line, so force the ones we need after parsing.
int __fastcall ArgManager_Parse_Hook(void* ArgManager, void*, int argc, char** argv)
{
	int result = hb_ArgManager_Parse.fun(ArgManager, argc, argv);

	if (NoAutoReset) *(BYTE*)_ArgManager_NoAutoReset = 1; // Don't reset the player car when it's slower than 50 MPH for 2 seconds
	if (WheelForceFeedback) *(BYTE*)_ArgManager_eaforcefeedback = 1; // PC always looks for the force feedback axes

	// The command line's -beacons wins
	if (RoofBeacon != ROOFBEACON_GVR && !*(BYTE*)_ArgManager_beacons)
	{
		*(BYTE*)_ArgManager_beacons = 1;
		sprintf_s((char*)_ArgManager_beacons_Value, 24, "%d", RoofBeacon);
	}

	return result;
}
