#pragma once

#include "Attrib.h"
#include "EasterEggs.h"
#include "Defines.h"

struct FEStateManager;

#define REWARDCARD_NUM_ONLINE_CARDS 40
#define REWARDCARD_NUM_ONLINE_REWARDS 20

enum eOnlineRewardCards // [Profile] OnlineRewardCards
{
	ONLINEREWARDCARDS_OFF,
	ONLINEREWARDCARDS_CHEAT, // With a cheat code in the main menu
	ONLINEREWARDCARDS_START, // As soon as a profile gets to the main menu
};

struct eRewardCard // FERewardCardManager::eRewardCard
{
	bool Unlocked;
	bool New;
};

struct eRewardCardReward // FERewardCardManager::eRewardCardReward
{
	Hash Key;
	bool Unlocked;
	bool New;
};

struct FERewardCardManager // PS3 symbols, same layout on PC and arcade
{
	BYTE Bases[20]; // IMemcardSavable, IStatsOnlineNotifyFE
	int mRewardCardConditions[74];
	int* mConditionsBuffer;
	eRewardCard mRewardCards[100];
	eRewardCard* mCardBuffer;
	eRewardCardReward mRewards[30];
	eRewardCardReward* mRewardsBuffer;
	int mDownloadState;
	eRewardCard mOnlineRewardCards[REWARDCARD_NUM_ONLINE_CARDS]; // 4 rewards x 10 cards
	eRewardCard* mOnlineCardBuffer;
	eRewardCardReward mOnlineRewards[REWARDCARD_NUM_ONLINE_REWARDS];
	eRewardCardReward* mOnlineRewardsBuffer;
	BYTE OnlineXpRewards; // OnlineXPUnlocks
	bool OnlineStatsReady;
	void* mListener;
	bool mForceChyron;
};

static_assert(offsetof(FERewardCardManager, mRewardCards) == 320);
static_assert(offsetof(FERewardCardManager, mRewards) == 524);
static_assert(offsetof(FERewardCardManager, mOnlineRewardCards) == 772);
static_assert(offsetof(FERewardCardManager, mOnlineRewards) == 856);
static_assert(sizeof(FERewardCardManager) == 0x408);

#define _FERewardCardManager ADDR(0x9FE61C) // FERewardCardManager*
#define FEREWARDCARDMANAGER_PROCESSREWARDS_CHYRON ADDR(0x492B4D) // FeChyron::Summon("You have unlocked ...")
#define LANGHASH_ONLINE_EXCLUSIVE_REWARDS 0xC216FAC3 // "Online Exclusive Rewards"

inline void(__thiscall* FERewardCardManager_ProcessRewards)(FERewardCardManager* Manager, bool IsBufferOp) = (void(__thiscall*)(FERewardCardManager*, bool))ADDR(0x492870); // Gives the rewards whose cards are all unlocked

// OnlineXPUnlocks::ProcessOnlineXPLevel gives the rewards of every online level up to the player's (attribute class 0x2D90E13A, levels 1 - 50)
#define ONLINEXP_MAX_LEVEL 50

void __cdecl FERewardCardManager_FeChyron_Summon_Hook(const char* Text, int Type, bool Unknown);
void OnlineRewardCards_Install();

extern bool HideRewardChyrons;

extern bool UnlockingOnlineXPRewards;
