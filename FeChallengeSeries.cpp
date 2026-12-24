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
#include "FeChallengeSeries.h"

// 0x5BF67B (FeChallengeSeries::Setup): the selected year's list
void __fastcall FeChallengeSeries_RefreshChallengeList_Hook(void* Screen, void*)
{
	ArcadeCareer::RestoreRules();
	ArcadeCareer::EndCarSelect();
	if (ArcadeCareer::Active)
	{
		ArcadeCareer::LoadCompletion();
		ArcadeCareer::LogEventTracks();
	}

	hb_FeChallengeSeries_RefreshChallengeList.fun(Screen);

	if (ArcadeCareer::Active) ArcadeCareer::SetTitle();
}

// 0x8C7DFC (FeChallengeSeries vtable, RefreshHeader): the info panel and looks for Arcade Career events
void __fastcall FeChallengeSeries_RefreshHeader_Hook(ArrayScroller* Scroller)
{
	hb_FeChallengeSeries_RefreshHeader.fun(Scroller);
	ArcadeCareer::OnRefreshHeader(Scroller);
}
