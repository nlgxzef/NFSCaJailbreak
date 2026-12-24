#include "stdafx.h"
#include "GvrCheckpointManager.h"
#include "Settings.h"
#include "GRaceStatus.h"
#include "DebugLog.h"

// 0x5D61C3 (GvrCheckpointManager::Init, tail call), 0x5E1E65 (GVR checkpoint setup on track load)
// The checkpoint loader compares GvrCheckpointData.hoo entries with the race name from the command line.
// Without -race, the name is NULL and _stricmp crashes, so skip it.
// [Fixes] GVRCheckpointDataReload: read it again for every race, the loader only reads it once (_GvrCheckpointDataLoaded).
void GvrCheckpointManager_LoadCheckpointData_Hook()
{
	if (GVRRaceProgressReset) GvrCheckpointManager_ResetRaceProgress();
	if (GVRCheckpointDataReload)
	{
		// The parser never clears Start and Finish: a race with fewer entries than the last one kept its last entry's Finish (a 3 lap race finished after 2)
		*(bool*)_GvrCheckpointDataLoaded = false;
		memset((void*)_GvrCheckpointEntries, 0, GVR_MAX_CHECKPOINT_ENTRIES * sizeof(GvrCheckpointEntry));
		*(int*)_GvrCheckpointEntryCount = 0;
	}
	if (GvrCheckpointManager_GetRaceName())
		hb_GvrCheckpointManager_LoadCheckpointData.fun();
}

// [Fixes] GVRRaceProgressReset: GVR clears its race progress in GvrCheckpointManager::Init only, the cabinet runs it for every race.
// From the front end, every race kept the last one's checkpoint and lap counters, timer expiry and finish flags:
// a circuit whose checkpoints share one banner finished (as a DNF) when the player first crossed the start line, and the timer and finish flags held the brake in the intro,
// which AutoReverse turned into reverse. Clear them like Init does, before the race's checkpoints are set up (its race data is read again by GVRCheckpointDataReload).
void GvrCheckpointManager_ResetRaceProgress()
{
	GvrCheckpointManager_FreeBanners(); // The last race's banners, the new ones are registered after this
	memset((void*)_GvrRacerCheckpoint, 0, GVR_MAX_RACERS * sizeof(int));
	memset((void*)_GvrRacerLap, 0, GVR_MAX_RACERS * sizeof(int));
	*(int*)_GvrPlayerLap = 0;
	*(float*)_GvrRaceTimerMessageTime = 0.0f;
	*(bool*)_GVRFinishCheckpointHit = false;
	*(bool*)_GvrRaceTimeExpiredDNF = false;
	*(bool*)_GvrRaceTimeExpiredInput = false;
	*(bool*)_GVRPlayerFinished = false;
}

// 0x5FE448 (GRacerInfo_HandleCheckpointTrigger, call GvrCheckpoint_Triggered)
// [Fixes] GVRStartLineFix: every racer has to cross GVR's start banner (entry 0) before its checkpoints and laps count. GVR's cabinet grid has all of them behind it,
// the game's grids put the AI past it: their first crossing came at the end of lap 1 and counted as the start, and they turned back for the same banner (entry 1) behind them.
// A racer whose first banner comes late in the race and is entry 1's crossed the start line already: count the start, then this banner.
void __cdecl GvrCheckpoint_Triggered_Hook(int BannerID, void* Simable)
{
	GRaceStatus* RaceStatus = GetRaceStatus();
	GvrCheckpointEntry* Entries = (GvrCheckpointEntry*)_GvrCheckpointEntries;
	if (RaceStatus && *(int*)_GvrCheckpointEntryCount >= 2 && BannerID == Entries[1].BannerID && GRaceStatus_GetRaceTime(RaceStatus) > GVR_START_LINE_MISSED_TIME)
	{
		int RacerIndex = GRaceStatus_GetRacerIndex(RaceStatus, Simable);
		if (RacerIndex >= 0 && RacerIndex < RaceStatus->mRacerCount)
		{
			int Index = RaceStatus->mRacerInfo[RacerIndex].mIndex;
			if (Index >= 0 && Index < GVR_MAX_RACERS && ((int*)_GvrRacerCheckpoint)[Index] == 0)
			{
				DebugLog("GvrCheckpoint: racer %d missed the start banner %d, counted before banner %d", Index, Entries[0].BannerID, BannerID);
				GvrCheckpoint_Triggered(Entries[0].BannerID, Simable);
			}
		}
	}
	GvrCheckpoint_Triggered(BannerID, Simable);
}
