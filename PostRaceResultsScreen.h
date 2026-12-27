#pragma once

#include "InGameFunctions.h"
#include "GRaceStatus.h"
#include "Defines.h"
#include "GRacerInfo.h"

// GVR: racers in finishing order for its results list, filled by GvrCheckpoint_Triggered
struct GVRRaceResult
{
	GRacerInfo* RacerInfo;
	bool FinishedRacing;
	bool DNF;
};

static_assert(sizeof(GVRRaceResult) == 8);

inline injector::hook_back<void(*)(bool PlayerWon)> hb_FE_ShowPostRaceScreen;
void FE_ShowPostRaceScreen_Hook(bool PlayerWon);
void GVRRaceResults_Fill();
bool GVRPostRaceResults_PlayerFinished_Hook();

// FePostRaceResults (PS3 symbols; PC and Arcade have the same layout up to here). GVR's has its finishing order objects after it.
struct FePostRaceResults
{
	void* vtable;
	bool mPlaySound;
	unsigned int mDirectionForNextSound;
	const char* PackageFilename;
	BYTE MenuScreenRest[24]; // ConstructData, IsGarageScreen, mCancelButtonSystemSetting, pStringRandomizer
	int mPlayerCrewWon; // 40
	bool mShowRewards;
	bool mShowUnlocks;
	int mNumRewardCardRewards;
	int mRewardIndexShowing;
	bool mStandingsAvailable;
	bool mRestartAvailable;
	int mIndexOfPlayer;
	int mRacerPosition;
	int mTimer;
	BYTE m_AnimatedTextWidget[1184]; // FEAnimatedTextWidget
	BYTE m_AnimatedTextWidgetUnlocks[1184];
};

static_assert(offsetof(FePostRaceResults, PackageFilename) == 12);
static_assert(offsetof(FePostRaceResults, mPlayerCrewWon) == 40);
static_assert(offsetof(FePostRaceResults, mNumRewardCardRewards) == 48);
static_assert(offsetof(FePostRaceResults, mStandingsAvailable) == 56);
static_assert(offsetof(FePostRaceResults, mIndexOfPlayer) == 60);
static_assert(offsetof(FePostRaceResults, m_AnimatedTextWidget) == 72);
static_assert(offsetof(FePostRaceResults, m_AnimatedTextWidgetUnlocks) == 1256);
static_assert(sizeof(FePostRaceResults) == 2440);

#define FEPOSTRACERESULTS_PACKAGE "FePostRaceResults.fng"
#define FEPOSTRACERESULTS_VTABLE_NOTIFICATIONMESSAGE ADDR(0x8C2E4C)
#define FEANIMATEDTEXTWIDGET_VTABLE_DRAW 1
#define FEMSG_SCREEN_TICK 0xC98356BA
#define FEMSG_REWARD_1_START_ANIMATION_DONE 0xE5709685
#define FEMSG_REWARD_1_EXIT_ANIMATION_DONE 0xA3DE43D1

inline void(__thiscall* FePostRaceResults_SetupGameModes)(FePostRaceResults* Screen, int EventType) = (void(__thiscall*)(FePostRaceResults*, int))ADDR(0x5814A0);
inline void(__thiscall* FePostRaceResults_SetupCareer)(FePostRaceResults* Screen) = (void(__thiscall*)(FePostRaceResults*))ADDR(0x57B190);
inline void(__thiscall* FePostRaceResults_SetupChallengeSeries)(FePostRaceResults* Screen) = (void(__thiscall*)(FePostRaceResults*))ADDR(0x57B420);
inline void(__thiscall* FePostRaceResults_SetupCanyonIntermission)(FePostRaceResults* Screen) = (void(__thiscall*)(FePostRaceResults*))ADDR(0x57AE00);
inline void(__thiscall* FePostRaceResults_SetupRewardCardReward)(FePostRaceResults* Screen, int Index) = (void(__thiscall*)(FePostRaceResults*, int))ADDR(0x57B0B0);
inline void(__thiscall* FEAnimatedTextWidget_Setup)(void* Widget, const char* PackageName, const char* Text, Hash AnimatedTextData, Hash ScrollRegion, Hash String, float* Delay) = (void(__thiscall*)(void*, const char*, const char*, Hash, Hash, Hash, float*))ADDR(0x55ABF0);

void __fastcall FePostRaceResults_Setup_Hook(FePostRaceResults* Screen);
void __fastcall FePostRaceResults_NotificationMessage_Hook(FePostRaceResults* Screen, void*, Hash Message, void* Object, unsigned int Param1, unsigned int Param2);
const char* GetPostRaceResultsPackageName_Hook();
inline injector::hook_back<void(__thiscall*)(FePostRaceResults* Screen)> hb_FePostRaceResults_Setup; // 0x586160
inline injector::hook_back<void(__thiscall*)(FePostRaceResults* Screen, Hash Message, void* Object, unsigned int Param1, unsigned int Param2)> hb_FePostRaceResults_NotificationMessage; // 0x589910
inline injector::hook_back<const char*(*)()> hb_GetPostRaceResultsPackageName; // 0x640690

// 0x586160 (2 references)
inline const GameAddress FePostRaceResults_Setup_Calls[] =
{
	0x533F93, 0x5898EE,
};
