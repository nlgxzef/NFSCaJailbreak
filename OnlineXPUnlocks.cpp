#include "stdafx.h"
#include "FERewardCardManager.h"
#include "ArcadeCareer.h"
#include "DALIDs.h"
#include "DebugLog.h"
#include "Settings.h"
#include "UserProfile.h"
#include "DALManager.h"
#include "OnlineXPUnlocks.h"

// 0x4893D1 (OnlineXPUnlocks::ProcessOnlineXPLevel): the player's online level, which EA's servers keep
void __fastcall OnlineXPUnlocks_GetLevel_Hook(void*, void*, int* Value, int Arg1, int Arg2, int Arg3)
{
	if (UnlockingOnlineXPRewards) *Value = ONLINEXP_MAX_LEVEL;
	else DALManager_GetInt((void*)_gTheDALManager, DAL_STATSMETRICS_ONLINE_XP_LEVEL, Value, Arg1, Arg2, Arg3);
}
