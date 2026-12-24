#include "stdafx.h"
#include "PostRaceResultsScreen.h"
#include "ArcadeCareer.h"
#include "Settings.h"
#include "PCFNGs.h"
#include "DebugLog.h"
#include "DALManager.h"
#include "MenuScreen.h"

static int GetDALInt(int ValueID, int Default = 0, int Arg1 = -1)
{
	int Value = Default;
	DALManager_GetInt((void*)_gTheDALManager, ValueID, &Value, Arg1, -1, -1);
	return Value;
}

// 0x60F0C0 (FE_ShowPostRaceScreen)
// GVR shows its own results card (FePostRaceResults with "YOU DID NOT FINISH" etc.) which can't be left.
// Show the results through EShowResults like PC.
void FE_ShowPostRaceScreen_Hook(bool PlayerWon)
{
	ArcadeCareer::OnRaceEnd(PlayerWon);

	if (!PCPostRaceResults)
	{
		hb_FE_ShowPostRaceScreen.fun(PlayerWon);
		return;
	}

	GRaceStatus* RaceStatus = GetRaceStatus();
	if (RaceStatus)
	{
		if (FinalizeRaceStats) GRaceStatus_FinalizeRaceStats(RaceStatus);
		GRaceParameters* RaceParameters = RaceStatus->mRaceParms;
		if (RaceParameters && GRaceParameters_GetRaceType(RaceParameters) == GRACE_TYPE_ENCOUNTER)
		{
			FE_ShowEncounterPostRaceScreen(PlayerWon);
			return;
		}
	}

	void* Event = EventSys_Event_Allocate(8, 0);
	if (Event) EShowResults_EShowResults(Event);
}

// GVR's results list reads its own finishing order table, which only its checkpoint banners fill (GvrCheckpoint_Triggered). Fill it from the race's rankings like PC.
void GVRRaceResults_Fill()
{
	GRaceStatus* RaceStatus = GetRaceStatus();
	GVRRaceResult* Results = (GVRRaceResult*)_GVRRaceResults;
	memset(Results, 0, GVRRACERESULTS_COUNT * sizeof(GVRRaceResult));
	if (!RaceStatus) return;

	// Sort the racers by ranking
	GRacerInfo* Racers[GVRRACERESULTS_COUNT];
	int NumRacers = min(RaceStatus->mRacerCount, GVRRACERESULTS_COUNT);
	for (int i = 0; i < NumRacers; i++) Racers[i] = &RaceStatus->mRacerInfo[i];
	std::stable_sort(Racers, Racers + NumRacers, [](GRacerInfo* a, GRacerInfo* b) { return a->mRanking < b->mRanking; });

	for (int i = 0; i < NumRacers; i++)
	{
		Results[i].RacerInfo = Racers[i];
		Results[i].FinishedRacing = Racers[i]->mFinishedRacing;
		Results[i].DNF = GTimer_GetTime(&Racers[i]->mRaceTimer) >= 999.9f;
	}
}

// 0x586778 (PostRaceResultsScreen, results list)
// GVR shows its "You did not finish" sign (DNF_GROUP) and hides the results unless the player hit its finish checkpoint banner (GvrCheckpoint_Triggered).
// The race ends with PC's own finish line, so also count the player as finished when the race didn't mark them DNF, or when their crew won.
bool GVRPostRaceResults_PlayerFinished_Hook()
{
	if (*(bool*)_GVRFinishCheckpointHit) return true;

	GVRRaceResults_Fill();

	if (GetDALInt(DAL_PLAYER_DID_PLAYERS_CREW_WIN)) return true;
	return !GetDALInt(DAL_RACER_DNF, 1, 0);
}

// PC's results screen. GVR changed four things:
// - It opens FEPostRaceResults_wide.fng, its own card, instead of FePostRaceResults.fng (GetPostRaceResultsPackageName_Hook)
// - FePostRaceResults::Setup looks up the card's objects, doesn't call SetupWinLoseBar or SetupRewardCards, hides the career, timer and help groups
//   PC shows and never sends the message that brings the screen in (SET_CAREER_STATE etc.)
// - NotificationMessage fills the card with the racers' names and times (or drift scores) every tick
// - and quits the game after 7.5 seconds
// The rest (SetupGameModes, SetupCareer, SetupChallengeSeries, the stats pages and FEPostRaceStateManager) is the same as PC.

static void SetResultsScript(const char* Package, const char* ObjectName, const char* ScriptName)
{
	FEObject* Object = (FEObject*)FEngFindObject(Package, FEHashUpper(ObjectName));
	if (Object) FEObject_SetScript(Object, FEHashUpper(ScriptName), true);
}

static void HideResultsObject(const char* Package, const char* ObjectName)
{
	FEObject* Object = (FEObject*)FEngFindObject(Package, FEHashUpper(ObjectName));
	if (Object) FEObject_SetVisibility(Object, false);
}

static void SendResultsMessage(const char* Package, const char* MessageName)
{
	FEngQueuePackageMessage(*(void**)_FEngManager, FEHashUpper(MessageName), Package, 0);
}

// PC 0x5D6590 (FePostRaceResults::SetupWinLoseBar)
static void SetupWinLoseBar(FePostRaceResults* Screen)
{
	const char* Package = Screen->PackageFilename;
	const Hash Title = FEHashUpper("WINNER_TITLE");
	bool IsCarClassSelect = GetDALInt(DAL_EVENT_IS_CAR_CLASS_SELECT_RACE) != 0;
	if (IsCarClassSelect) Screen->mPlayerCrewWon = 1;
	bool Won = Screen->mPlayerCrewWon == 1;

	for (const char* Object : { "CAMO_BACKGROUND", "DOTTED_LINES", "POSITION_TITLE" }) SetResultsScript(Package, Object, Won ? "WIN" : "LOSE");
	if (!Won)
	{
		HideResultsObject(Package, "CAREER_TEXT_GROUP");
		HideResultsObject(Package, "UNLOCK_GROUP");
	}
	SetResultsScript(Package, Won ? "STAR_IMAGE" : "STAR_LOSE", "APPEAR");
	HideResultsObject(Package, Won ? "STAR_LOSE" : "STAR_IMAGE");
	if (IsCarClassSelect) return; // Setup sets the title

	const char* CrewTitle = Won ? "MENU_POSTRACE_WIN" : "MENU_POSTRACE_LOSE";
	const char* PlayerTitle = Won ? "MENU_POSTRACE_WIN_NO_CREW" : "MENU_POSTRACE_LOSE_NO_CREW";
	if (GetDALInt(DAL_EVENT_IS_CHALLENGE))
	{
		FEngSetLanguageHash(Package, Title, FEHashUpper(GetDALInt(DAL_EVENT_IS_ONLINE) ? CrewTitle : PlayerTitle));
	}
	else if (Won && GetDALInt(DAL_EVENT_IS_SPLIT_SCREEN))
	{
		const char* Player = GetLocalizedString(FEHashUpper(GetDALInt(DAL_PLAYER_DID_PLAYERS_CREW_WIN) ? "COMMON_PLAYER_1" : "COMMON_PLAYER_2"));
		FEngPrintf(Package, Title, GetLocalizedString(FEHashUpper("MENU_POSTRACE_SPLIT_WIN")), Player);
	}
	else if (GetDALInt(DAL_EVENT_IS_CAREER) && GetDALInt(DAL_CAREER_STARTED))
	{
		char CrewName[16] = {};
		DALManager_GetString((void*)_gTheDALManager, DAL_CAREER_CREW_NAME, CrewName, 15, -1, -1, -1);
		FEngPrintf(Package, Title, GetLocalizedString(FEHashUpper(Won ? "MENU_POSTRACE_CREW_WIN" : "MENU_POSTRACE_CREW_LOSE")), CrewName);
	}
	else
	{
		FEngSetLanguageHash(Package, Title, FEHashUpper(GetDALInt(DAL_EVENT_IS_CREW_RACE) ? CrewTitle : PlayerTitle));
	}
}

// PC 0x5DD8F0 (FePostRaceResults::SetupRewardCards)
static void SetupRewardCards(FePostRaceResults* Screen)
{
	int NumCards = GetDALInt(DAL_REWARDS_NUM_CARDS_UNLOCKED, 0, 1);
	Screen->mNumRewardCardRewards = GetDALInt(DAL_REWARDS_NUM_REWARDS_UNLOCKED, Screen->mNumRewardCardRewards, 1);
	if (NumCards <= 0 && Screen->mNumRewardCardRewards <= 0) return;

	SetResultsScript(Screen->PackageFilename, "REWARD_CARD_GROUP", "SHOW");
	Screen->mShowRewards = true;
	Screen->mRewardIndexShowing = 0;
	if (NumCards > 0)
	{
		char Text[400] = {};
		float Delay = 0.0f;
		DALManager_GetString((void*)_gTheDALManager, DAL_REWARDS_NEW_CARD_UNLOCK, Text, sizeof(Text), 1, -1, -1);
		FEAnimatedTextWidget_Setup(Screen->m_AnimatedTextWidget, Screen->PackageFilename, Text,
			FEHashUpper("ANIMATED_TEXT_DATA"), FEHashUpper("ANIMATED_TEXT_SCROLL_REGION"), FEHashUpper("ANIMATED_TEXT_DATA_MAIN"), &Delay);
	}
	for (int i = 0; i < 2 && i < Screen->mNumRewardCardRewards; i++) FePostRaceResults_SetupRewardCardReward(Screen, i);
}

// PC 0x5D5FA0: the message that brings the screen in
static const char* GetResultsStateMessage(FePostRaceResults* Screen, bool IsCareer)
{
	bool Unlocks = Screen->mShowUnlocks, Rewards = Screen->mShowRewards;
	if (!Screen->mPlayerCrewWon) return Rewards ? "SET_LOSE_REWARDS" : "SET_LOSE";
	if (IsCareer)
	{
		if (Unlocks) return Rewards ? "SET_CAREER_REWARD_UNLOCK" : "SET_CAREER_UNLOCK_STATE";
		return Rewards ? "SET_CAREER_REWARDS_STATE" : "SET_CAREER_STATE";
	}
	if (Unlocks) return Rewards ? "SET_QR_UNLOCK_REWARD" : "SET_QR_UNLOCK_STATE";
	return Rewards ? "SET_QR_REWARD_STATE" : "SET_QR_STATE";
}

// PC 0x5E2080 (FePostRaceResults::Setup)
static void SetupPCResults(FePostRaceResults* Screen)
{
	const char* Package = Screen->PackageFilename;
	int EventType = GetDALInt(DAL_EVENT_TYPE, -1);
	bool IsCareer = GetDALInt(DAL_EVENT_IS_CAREER) != 0;
	bool IsChallenge = GetDALInt(DAL_EVENT_IS_CHALLENGE) != 0;
	bool IsOnlineRace = GetDALInt(DAL_EVENT_IS_ONLINE) != 0;
	int IsIntermission = GetDALInt(DAL_EVENT_IS_INTERMISSION, -1);

	Screen->mIndexOfPlayer = 0;
	Screen->mRacerPosition = 0;
	Screen->mShowRewards = false;
	Screen->mShowUnlocks = false;
	Screen->mPlayerCrewWon = GetDALInt(DAL_PLAYER_DID_PLAYERS_CREW_WIN, Screen->mPlayerCrewWon);

	if (IsOnlineRace && IsIntermission)
	{
		HideResultsObject(Package, "HELP_GROUP");
		HideResultsObject(Package, "PC_HELP_HIDE_SHOW");
	}
	if (IsIntermission == 1)
	{
		if (EventType == 9) FePostRaceResults_SetupCanyonIntermission(Screen);
		return;
	}

	// The second player won
	if (GetDALInt(DAL_EVENT_IS_SPLIT_SCREEN) && !Screen->mPlayerCrewWon && !IsChallenge)
	{
		Screen->mIndexOfPlayer = 1;
		Screen->mPlayerCrewWon = 1;
	}
	if (!GetDALInt(DAL_EVENT_IS_RANKED))
	{
		HideResultsObject(Package, "HELP_BUTTON_4");
		HideResultsObject(Package, "PC_HELP_THREE");
	}
	if (IsOnlineRace)
	{
		Screen->mRestartAvailable = false;
		SendResultsMessage(Package, "POST_ONLINE_2_BUTTONS");
	}
	else HideResultsObject(Package, "TIMER_GROUP");

	FEngSetLanguageHash(Package, FEHashUpper("GAMESTATS_GROUP"), FEHashUpper("MENU_POSTRACE_VIEW_STANDINGS"));
	FEngSetLanguageHash(Package, FEHashUpper("PC_TWO_TEXT_GROUP"), FEHashUpper("MENU_POSTRACE_VIEW_STANDINGS"));
	FePostRaceResults_SetupGameModes(Screen, EventType);
	SetupWinLoseBar(Screen);
	if (GetDALInt(DAL_EVENT_IS_REWARD_CARD_RACE)) SetupRewardCards(Screen);
	if (IsCareer) FePostRaceResults_SetupCareer(Screen);
	else
	{
		HideResultsObject(Package, "CAREER_TEXT_GROUP");
		if (IsChallenge) FePostRaceResults_SetupChallengeSeries(Screen);
	}
	if (GetDALInt(DAL_EVENT_IS_CAR_CLASS_SELECT_RACE))
	{
		FEngSetLanguageHash(Package, FEHashUpper("WINNER_TITLE"), FEHashUpper("MENU_POSTRACE_CANYON_COMPLETE"));
		FEngSetLanguageHash(Package, FEHashUpper("POSITION_TITLE"), FEHashUpper("MENU_POSTRACE_TESTDRIVE_COMPLETE"));
	}

	const char* StateMessage = GetResultsStateMessage(Screen, IsCareer);
	SendResultsMessage(Package, StateMessage);
	DebugLog("PC results screen: event type %d, won %d, position %d, %s", EventType, Screen->mPlayerCrewWon, Screen->mRacerPosition, StateMessage);
}

static bool IsPCResultsScreen(FePostRaceResults* Screen)
{
	return PCFNGs_IsPCPackage((FEPackage*)FEngFindPackage(Screen->PackageFilename));
}

// 0x586160 (FePostRaceResults::Setup)
void __fastcall FePostRaceResults_Setup_Hook(FePostRaceResults* Screen)
{
	if (IsPCResultsScreen(Screen)) SetupPCResults(Screen);
	else hb_FePostRaceResults_Setup.fun(Screen);
}

// 0x8C2E4C (FePostRaceResults vtable, NotificationMessage), port of PC 0x5DCE60
void __fastcall FePostRaceResults_NotificationMessage_Hook(FePostRaceResults* Screen, void*, Hash Message, void* Object, unsigned int Param1, unsigned int Param2)
{
	if (!IsPCResultsScreen(Screen))
	{
		hb_FePostRaceResults_NotificationMessage.fun(Screen, Message, Object, Param1, Param2);
		return;
	}

	MenuScreen_NotificationMessage(Screen, Message, Object, Param1, Param2);
	switch (Message)
	{
	case FEMSG_SCREEN_TICK:
	{
		auto Draw = [](void* Widget) { (*(void(__thiscall***)(void*))Widget)[FEANIMATEDTEXTWIDGET_VTABLE_DRAW](Widget); };
		if (Screen->mShowRewards) Draw(Screen->m_AnimatedTextWidget);
		Draw(Screen->m_AnimatedTextWidgetUnlocks);
		break;
	}
	case FEMSG_REWARD_1_START_ANIMATION_DONE:
		if (Screen->mNumRewardCardRewards <= 2) break;
		SetResultsScript(Screen->PackageFilename, "REWARD_GROUP_1", "EXIT_ANIMATION");
		if (Screen->mNumRewardCardRewards > Screen->mRewardIndexShowing + 1) SetResultsScript(Screen->PackageFilename, "REWARD_GROUP_2", "EXIT_ANIMATION");
		break;
	case FEMSG_REWARD_1_EXIT_ANIMATION_DONE: // The next two rewards
		Screen->mRewardIndexShowing += 2;
		if (Screen->mRewardIndexShowing >= Screen->mNumRewardCardRewards) Screen->mRewardIndexShowing = 0;
		FePostRaceResults_SetupRewardCardReward(Screen, Screen->mRewardIndexShowing);
		SetResultsScript(Screen->PackageFilename, "REWARD_GROUP_1", "START_ANIMATION");
		if (Screen->mNumRewardCardRewards <= Screen->mRewardIndexShowing + 1) break;
		FePostRaceResults_SetupRewardCardReward(Screen, Screen->mRewardIndexShowing + 1);
		SetResultsScript(Screen->PackageFilename, "REWARD_GROUP_2", "START_ANIMATION");
		break;
	}
}

// 0x640690: GVR returns FEPostRaceResults_wide.fng unless the resolution is 800x600
const char* GetPostRaceResultsPackageName_Hook()
{
	return PCFNGs_IsPCResults() ? FEPOSTRACERESULTS_PACKAGE : hb_GetPostRaceResultsPackageName.fun();
}
