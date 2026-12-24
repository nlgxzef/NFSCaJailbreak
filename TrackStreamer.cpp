#include "stdafx.h"
#include "TrackStreamer.h"
#include "ArcadeCareer.h"
#include "DebugLog.h"
#include "Settings.h"

bool TrackStreamer_KeepUnneededSections = false;

// Unloads the island sections the zone doesn't need, and the needed one if the grid isn't its island, so it gets activated again and switches the grid
static void TrackStreamer_UnloadIslandSections(TrackStreamer* Streamer)
{
	WGridMaker* GridMaker = *(WGridMaker**)_TheWGridMaker;
	if (!GridMaker) return;

	TrackStreamingSection* Needed = nullptr;
	int NumNeeded = 0;
	int NumUnloaded = 0;
	bool GridIslandUnloaded = false;
	*(bool*)_PostLoadFixupDisabled = true;
	for (int i = 0; i < Streamer->NumTrackStreamingSections; i++)
	{
		TrackStreamingSection* Section = &Streamer->pTrackStreamingSections[i];
		if (Section->SectionNumber < TRACKSTREAMER_ISLAND_FIRST || Section->SectionNumber > TRACKSTREAMER_ISLAND_LAST) continue;
		if (Section->CurrentlyVisible)
		{
			Needed = Section;
			NumNeeded++;
		}
		else if (Section->Status == TRACKSTREAMINGSECTION_ACTIVATED)
		{
			if (GridMaker->IslandGroup && GridMaker->IslandSection == Section->SectionNumber) GridIslandUnloaded = true;
			TrackStreamer_UnactivateSection(Streamer, Section);
			NumUnloaded++;
		}
	}

	// Two islands at once would keep switching, so only one
	bool GridIsNeeded = GridMaker->IslandGroup && !GridIslandUnloaded && Needed && GridMaker->IslandSection == Needed->SectionNumber;
	if (NumNeeded == 1 && Needed->Status == TRACKSTREAMINGSECTION_ACTIVATED && !GridIsNeeded)
	{
		DebugLog("TrackStreamer: collision grid is island %d, reloading %s", GridMaker->IslandGroup ? GridMaker->IslandSection : 0, Needed->SectionName);
		TrackStreamer_UnactivateSection(Streamer, Needed);
		NumUnloaded++;
	}
	*(bool*)_PostLoadFixupDisabled = false;

	// Like SwitchZones after its own unloading
	if (NumUnloaded > 0)
	{
		PostLoadFixup();
		Streamer->SkipNextHandleLoad = true;
	}
}

// 0x73A926
void __fastcall TrackStreamer_DetermineStreamingSections_Hook(void* TrackStreamer, void*)
{
	TrackStreamer_DetermineStreamingSections(TrackStreamer);
	if (IslandGridFix) TrackStreamer_UnloadIslandSections((struct TrackStreamer*)TrackStreamer);
	if (TrackStreamerUnloadFix == TRACKSTREAMERUNLOAD_OFF) return;

	// GVR's own races keep what they preloaded, as long as there's room (unless TrackStreamerUnloadFix = 2)
	int LargestFree = bLargestMalloc(TRACKSTREAMER_POOL);
	TrackStreamer_KeepUnneededSections = TrackStreamerUnloadFix != TRACKSTREAMERUNLOAD_ALWAYS && ArcadeCareer::IsRaceActive() && LargestFree >= TRACKSTREAMER_KEEP_MIN_FREE;

	static int LowestFree = 0x7FFFFFFF;
	if (LargestFree < LowestFree)
	{
		LowestFree = LargestFree;
		DebugLog("TrackStreamer: largest free block %d KB, the lowest so far", LargestFree / 1024);
	}
}
