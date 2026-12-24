#include "stdafx.h"
#include "FERewardCardManager.h"
#include "ArcadeCareer.h"
#include "DALIDs.h"
#include "DebugLog.h"
#include "Settings.h"
#include "UserProfile.h"
#include "FEMainStateManager.h"
#include "OnlineXPUnlocks.h"
#include "FeChyron.h"

bool HideRewardChyrons = false;
bool UnlockingOnlineXPRewards = false;
static std::vector<EasterEggsData> EasterEggsTable; // The game's and Jailbreak's




// 0x492B4D (FERewardCardManager::ProcessRewards): one message for each reward. 0x48958A, 0x4895B9 (OnlineXPUnlocks::ProcessOnlineXPLevel): the new level's reward
void __cdecl FERewardCardManager_FeChyron_Summon_Hook(const char* Text, int Type, bool Unknown)
{
	if (!HideRewardChyrons) hb_FeChyron_Summon.fun(Text, Type, Unknown);
}

void OnlineRewardCards_Install()
{
	hb_FeChyron_Summon.fun = injector::MakeCALL(ONLINEXPUNLOCKS_CHYRON_1, FERewardCardManager_FeChyron_Summon_Hook, true).get();
	injector::MakeCALL(ONLINEXPUNLOCKS_CHYRON_2, FERewardCardManager_FeChyron_Summon_Hook, true);
	injector::MakeCALL(ONLINEXPUNLOCKS_GETLEVEL, OnlineXPUnlocks_GetLevel_Hook, true);
	injector::MakeNOP(ONLINEXPUNLOCKS_GETLEVEL + 5, 3, true);

	if (OnlineRewardCards == ONLINEREWARDCARDS_START)
	{
		injector::MakeCALL(FEREWARDCARDMANAGER_PROCESSREWARDS_CHYRON, FERewardCardManager_FeChyron_Summon_Hook, true);
		hb_FEMainStateManager_HandleEnterComplete.fun = injector::ReadMemory<decltype(hb_FEMainStateManager_HandleEnterComplete.fun)>(FEMAINSTATEMANAGER_HANDLEENTERCOMPLETE, true);
		injector::WriteMemory<void*>(FEMAINSTATEMANAGER_HANDLEENTERCOMPLETE, FEMainStateManager_HandleEnterComplete_Hook, true);
		return;
	}

	if (OnlineRewardCardsCode.empty() || OnlineRewardCardsCode.size() > EASTEREGG_KEYBUFFER_SIZE) return;

	EasterEggsData Egg = {};
	strcpy_s(Egg.code, OnlineRewardCardsCode.c_str());
	Egg.item = EASTER_EGG_ONLINE_REWARD_CARDS;
	Egg.unlock_message = LANGHASH_ONLINE_EXCLUSIVE_REWARDS;
	Egg.persistent = true;
	Egg.enabled = true;

	EasterEggs* Eggs = (EasterEggs*)_gEasterEggs;
	EasterEggsTable.assign(Eggs->EasterEggsTable, Eggs->EasterEggsTable + Eggs->NumberOfEasterEggs);
	EasterEggsTable.push_back(Egg);
	injector::WriteMemory<EasterEggsData*>(&Eggs->EasterEggsTable, EasterEggsTable.data(), true);
	injector::WriteMemory<unsigned int>(&Eggs->NumberOfEasterEggs, EasterEggsTable.size(), true);

	hb_FEMainStateManager_HandleEasterEgg.fun = injector::ReadMemory<decltype(hb_FEMainStateManager_HandleEasterEgg.fun)>(FEMAINSTATEMANAGER_HANDLEEASTEREGG, true);
	injector::WriteMemory<void*>(FEMAINSTATEMANAGER_HANDLEEASTEREGG, FEMainStateManager_HandleEasterEgg_Hook, true);
}
