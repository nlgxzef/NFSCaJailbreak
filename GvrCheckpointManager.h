#pragma once

#include "InGameFunctions.h"

inline char*(*GvrCheckpointManager_GetRaceName)() = (char*(*)())ADDR(0x5CFA60); // Returns NULL when the game isn't started with -race or -career
inline void(*GvrCheckpointManager_LoadCheckpointData)() = (void(*)())ADDR(0x5CFC10); // Reads GvrCheckpointData.hoo for current race

// bool: GvrCheckpointData.hoo was read (LoadCheckpointData reads it once). Cleared by GvrCheckpointManager::Init and at exit (0x5E1E50, CloseEverything):
// GVR plays one race a launch. In the front end every later race kept the first race's InitialTime, TimeAwards, banners and laps.
#define _GvrCheckpointDataLoaded ADDR(0xA0C0E0)

// GVR's race progress, cleared by GvrCheckpointManager::Init (0x5D6130) only: the cabinet runs InitializeEverything for every race
inline void(*GvrCheckpointManager_FreeBanners)() = (void(*)())ADDR(0x5E1E10); // Frees the registered checkpoint banners (CloseEverything)
#define _GvrRacerCheckpoint ADDR(0xA18BD8) // int[20], per racer index: the next checkpoint entry (GvrCheckpoint_Triggered)
#define _GvrRacerLap ADDR(0xA18C28)        // int[20], per racer index: laps done
#define GVR_MAX_RACERS 20
#define _GvrPlayerLap ADDR(0xA1E72C)       // int: racer 0's laps done
#define _GvrRaceTimerMessageTime ADDR(0xA0C314) // float: time of the last race timer message (GvrRaceTimer_Update)
#define _GvrRaceTimeExpiredDNF ADDR(0xA1E731) // bool: the race timer ran out (GvrRaceTimer_Expired), racers finishing after it are DNF (0x5FB440)
#define _GvrRaceTimeExpiredInput ADDR(0xA1E720) // bool: the race timer ran out, AIVehicleHuman::FetchInput forces no gas and 0.3 brake (GvrRaceTimer_Update clears it while racing)

// GvrCheckpointData.hoo's checkpoint list for the race (LoadCheckpointData 0x5CFC10): the parser sets Start on entry 0 and Finish on the last entry,
// and only clears Hit/Passed of the entries it reads
struct GvrCheckpointEntry
{
	bool Start;
	bool Finish;
	int TimeAward;
	int BannerID;
	bool Hit;    // +0xC: set for racer 0
	bool Passed; // +0xD
};
static_assert(sizeof(GvrCheckpointEntry) == 16);
#define _GvrCheckpointEntries ADDR(0xA0C190) // GvrCheckpointEntry[24], ends at 0xA0C310 (the parser's 25th entry would run into _GvrRaceTimerMessageTime)
#define GVR_MAX_CHECKPOINT_ENTRIES 24
#define _GvrCheckpointEntryCount ADDR(0xA0C328) // int
#define GVR_START_LINE_MISSED_TIME 10.0 // Seconds into the race: a racer's first banner later than this isn't its start crossing

inline void(__cdecl* GvrCheckpoint_Triggered)(int BannerID, void* Simable) = (void(__cdecl*)(int, void*))ADDR(0x5E6460);
#define GVRCHECKPOINT_TRIGGERED_CALL ADDR(0x5FE448) // GRacerInfo_HandleCheckpointTrigger
void __cdecl GvrCheckpoint_Triggered_Hook(int BannerID, void* Simable);

inline injector::hook_back<decltype(GvrCheckpointManager_LoadCheckpointData)> hb_GvrCheckpointManager_LoadCheckpointData;
void GvrCheckpointManager_LoadCheckpointData_Hook();
void GvrCheckpointManager_ResetRaceProgress();

// bools: GRaceParameters::GetStartPosition/GetStartDirection and GetFinishPosition/GetFinishDirection return GVR's banner positions (GvrCheckpoints_SetupTrack)
#define _GvrUseBannerStart ADDR(0xA1E774)
#define _GvrUseBannerFinish ADDR(0xA1E775)
