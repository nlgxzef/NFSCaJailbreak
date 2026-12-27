#pragma once

#include "Defines.h"
#include "FEStateManager.h"

// FE state managers (PS3 symbols, same layout on Arcade)
struct FEChallengeStateManager : FEStateManager
{
	int mStartDatumNum; // List position to return to, -1 = none
	Hash mRaceHash;
	bool mSoloChallenge;
};

static_assert(offsetof(FEChallengeStateManager, mStartDatumNum) == 0xC4);
static_assert(offsetof(FEChallengeStateManager, mRaceHash) == 0xC8);

#define _FEChallengeStateManager_vtable ADDR(0x8C54B0)
#define FECHALLENGESTATEMANAGER_START (_FEChallengeStateManager_vtable + 7 * 4)
#define FECHALLENGESTATEMANAGER_HANDLEISGAMEMODE (_FEChallengeStateManager_vtable + 20 * 4)
#define FECHALLENGESTATEMANAGER_HANDLEOPTIONSELECTED (_FEChallengeStateManager_vtable + 29 * 4)
#define FECHALLENGESTATEMANAGER_HANDLEPADBACK (_FEChallengeStateManager_vtable + 31 * 4)
#define FECHALLENGESTATEMANAGER_HANDLEBUTTONPRESSED (_FEChallengeStateManager_vtable + 10 * 4)
#define FECHALLENGESTATEMANAGER_HANDLESHOWDIALOG (_FEChallengeStateManager_vtable + 67 * 4)
#define FECHALLENGESTATEMANAGER_HANDLECHILDFLOWDONE (_FEChallengeStateManager_vtable + 13 * 4) // 0x5A5D20
