#include "stdafx.h"
#include "CodeCaves.h"
#include "DALIDs.h"
#include "ArcadeCareer.h"
#include "CustomStrings.h"
#include "Settings.h"
#include "UserProfile.h"
#include "VideoSettings.h"
#include "DebugLog.h"
#include "ScreenPrintf.h"
#include "PCFNGs.h"
#include "ArcadePresets.h"
#include "Game.h"
#include "GRaceStatus.h"
#include "GvrCheckpointManager.h"
#include "MemcardManager.h"
#include "CarSelectFilters.h"
#include "DALEvent.h"

// 0x8B0C8C (DALEvent vtable, GetInt): track name etc. from the event's GVR race
bool __fastcall DALEvent_GetInt_Hook(void* DAL, void*, int ValueID, int* Value, int Arg1, int Arg2, int Arg3)
{
	if (ArcadeCareer::IsEventHash(Arg1)) Arg1 = ArcadeCareer::GetRealEventHash(ArcadeCareer::HashEvent(Arg1));

	return hb_DALEvent_GetInt.fun(DAL, ValueID, Value, Arg1, Arg2, Arg3);
}

// 0x8B0C7C (DALEvent vtable, GetFloat): race length etc. from the event's GVR race
bool __fastcall DALEvent_GetFloat_Hook(void* DAL, void*, int ValueID, float* Value, int Arg1, int Arg2, int Arg3)
{
	if (ArcadeCareer::IsEventHash(Arg1)) Arg1 = ArcadeCareer::GetRealEventHash(ArcadeCareer::HashEvent(Arg1));

	return hb_DALEvent_GetFloat.fun(DAL, ValueID, Value, Arg1, Arg2, Arg3);
}
