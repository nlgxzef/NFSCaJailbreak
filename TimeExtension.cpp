#include "stdafx.h"
#include "DALIDs.h"
#include "FEngHud.h"
#include "DebugLog.h"
#include "Settings.h"
#include "VideoSettings.h"
#include "WidescreenHUD.h"
#include "PCFNGs.h"
#include "ArcadeCareer.h"
#include "GlobalVariables.h"
#include "CameraMover.h"
#include "eViewPlatInfo.h"
#include "DALManager.h"
#include "TimeExtension.h"

// TimeExtension::Update's time: GVR's time left, none after the player finished (GVR's race time keeps running)
bool __fastcall TimeExtension_Update_GetRaceTime_Hook(void* DALManager, void*, int ValueID, float* Value, int Arg1, int Arg2, int Arg3)
{
	if (ValueID == DAL_RACER_RACE_TIME && ArcadeCareer::UsesGVRTimer() && *(bool*)_GVRPlayerFinished)
	{
		*Value = 0.0f;
		return true;
	}
	return TimeExtension_GetRaceTime_Hook(DALManager, nullptr, ValueID, Value, Arg1, Arg2, Arg3);
}

bool __fastcall TimeExtension_GetRaceTime_Hook(void* DALManager, void*, int ValueID, float* Value, int Arg1, int Arg2, int Arg3)
{
	if (ValueID == DAL_RACER_RACE_TIME && ArcadeCareer::UsesGVRTimer())
	{
		*Value = ArcadeCareer::GetGVRTimeLeft();
		return true;
	}
	return DALManager_GetFloat(DALManager, ValueID, Value, Arg1, Arg2, Arg3);
}
