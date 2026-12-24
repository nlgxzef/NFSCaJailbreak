#include "stdafx.h"
#include "FERewardCardManager.h"
#include "ArcadeCareer.h"
#include "DALIDs.h"
#include "DebugLog.h"
#include "Settings.h"
#include "UserProfile.h"
#include "FEMainStateManager.h"
#include "OnlineXPUnlocks.h"

// The rewards of online levels 1 - 50 (cars, spoilers, wheels, exhausts, vinyls) aren't on the cards. The level whose rewards a profile already has is saved with it.
static bool UnlockOnlineXPRewards()
{
	UserProfile* Profile = GetUserProfile(0);
	if (!Profile || Profile->mOnlineXPLevel >= ONLINEXP_MAX_LEVEL) return false;

	bool Hidden = HideRewardChyrons;
	HideRewardChyrons = true; // It would only show the last level's reward
	UnlockingOnlineXPRewards = true;
	OnlineXPUnlocks_ProcessOnlineXPLevel();
	UnlockingOnlineXPRewards = false;
	HideRewardChyrons = Hidden;

	DebugLog("OnlineRewardCards: online XP level rewards given, level %d", Profile->mOnlineXPLevel);
	return Profile->mOnlineXPLevel >= ONLINEXP_MAX_LEVEL;
}

// The online cards need EA's servers (ranked races, online XP levels). Their rewards (vinyls, rims, the Pontiac GTO, Toyota MR2 and Porsche 911 GT3 RS) can't be earned without them.
// The game gives the rewards itself, the same as when the last card of a reward is unlocked. Saved with the profile.
static bool UnlockOnlineRewardCards()
{
	FERewardCardManager* Manager = *(FERewardCardManager**)_FERewardCardManager;
	if (!Manager) return false;

	int Unlocked = 0;
	for (eRewardCard& Card : Manager->mOnlineRewardCards)
	{
		if (Card.Unlocked) continue;
		Card.Unlocked = true;
		Card.New = true;
		Unlocked++;
	}
	if (!Unlocked) return false;

	FERewardCardManager_ProcessRewards(Manager, false);
	DebugLog("OnlineRewardCards: %d cards unlocked", Unlocked);
	return true;
}

static bool UnlockOnlineRewards()
{
	bool Cards = UnlockOnlineRewardCards();
	bool Levels = UnlockOnlineXPRewards();
	return Cards || Levels;
}

// 0x8C52F8 (FEMainStateManager vtable, HandleEasterEgg): a cheat code was typed
void __fastcall FEMainStateManager_HandleEasterEgg_Hook(FEStateManager* StateManager, void*, int Item)
{
	if (Item != EASTER_EGG_ONLINE_REWARD_CARDS)
	{
		hb_FEMainStateManager_HandleEasterEgg.fun(StateManager, Item);
		return;
	}

	// Again for another profile, the game only remembers that the code was typed since it started
	if (UnlockOnlineRewards()) FEStateManager_ShowDialog(StateManager, FEMAINSTATEMANAGER_STATE_EASTEREGG);
}

// 0x8C52FC (FEMainStateManager vtable, HandleEnterComplete): the main menu is up, with the profile loaded
void __fastcall FEMainStateManager_HandleEnterComplete_Hook(FEStateManager* StateManager)
{
	hb_FEMainStateManager_HandleEnterComplete.fun(StateManager);

	HideRewardChyrons = true;
	UnlockOnlineRewards();
	HideRewardChyrons = false;
}
