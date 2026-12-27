#pragma once

#include "stdafx.h"
#include "InGameFunctions.h"
#include "Defines.h"

// --- Unneeded map sections ([Fixes] TrackStreamerUnloadFix) ---
// Each time the player enters another zone, PC's TrackStreamer::SwitchZones (0x7A7F10) unloads the sections the new zone doesn't need.
// GVR skips that while its section preloading is on (the default), so every section driven through stays in memory. Its races are short enough for that,
// but free roam fills the pool: the next section that doesn't fit closes the game ("gTrackStreamPoolSize not big enough for track PRELOADING!", 0x7368FC).
#define TRACKSTREAMER_SWITCHZONES_DETERMINESECTIONS_CALL ADDR(0x73A926) // Marks the needed sections, right before the unloading
#define TRACKSTREAMER_SWITCHZONES_KEEPSECTIONS ADDR(0x73A931) // cmp byte_9D6590 (GVR's preloading is on), bl: the variable's address
#define TRACKSTREAMER_POOL 7 // bMalloc pool of the sections
#define TRACKSTREAMER_KEEP_MIN_FREE 0x2000000 // 32 MB in one piece: several times the biggest section, which needs a second block while it's activated

// --- Collision grid of the wrong island ([Fixes] IslandGridFix) ---
// The world collision grid (WGridMaker) is built for one island at a time: the city or one of the canyons. Each island's grid data is a chunk (0x3B802)
// in its own map section, Y90 to Y98 (2590 to 2598), and WWorld::Loader switches the grid to an island when its section is activated (SetIslandGroup 0x7914C0).
// SwitchZones never unloads Y sections, so after a canyon race the city's Y90 was still activated, nothing switched the grid back, and the city kept the canyon's
// grid: no collision and no road network ("Could not find a road network segment"), until a full reload. The other way round, a canyon whose section stayed
// activated from an earlier visit kept the city's grid. Now the island sections the zone doesn't need are unloaded, and the needed one is reloaded
// when the grid isn't its island, so activating it switches the grid again.
struct TrackStreamingSection // PS3 symbols, 0x5C bytes (TrackStreamer::FindSection 0x732490)
{
	char SectionName[8];
	short SectionNumber;
	char WasRendered;
	char CurrentlyVisible; // Needed by the current zone (bit per streaming position)
	int Status;
	BYTE Unknown10[0x3C];
	void* pMemory;
	BYTE Unknown50[4];
	int LoadedSize;
	BYTE Unknown58[4];
};
static_assert(offsetof(TrackStreamingSection, Status) == 0xC);
static_assert(offsetof(TrackStreamingSection, pMemory) == 0x4C);
static_assert(offsetof(TrackStreamingSection, LoadedSize) == 0x54);
static_assert(sizeof(TrackStreamingSection) == 0x5C);

struct TrackStreamer // Only the fields used here (PS3 symbols; PC moves the fields after StreamFilenames)
{
	TrackStreamingSection* pTrackStreamingSections;
	int NumTrackStreamingSections;
	BYTE Unknown8[0x290];
	bool SkipNextHandleLoad; // 0x298, set by SwitchZones after it unloads sections
};
inline void(__thiscall* TrackStreamer_DetermineStreamingSections)(void* TrackStreamer) = (void(__thiscall*)(void*))ADDR(0x738550); // (0x7A4680)
static_assert(offsetof(TrackStreamer, SkipNextHandleLoad) == 0x298);

struct WGridMaker // WGridMaker::SetIslandGroup (0x7914C0)
{
	void* Grid;
	void* MapGroup;
	void* IslandGroup; // The island the grid is built for
	int IslandSection; // Its map section (2590 to 2598)
};

#define TRACKSTREAMINGSECTION_ACTIVATED 4
#define TRACKSTREAMER_ISLAND_FIRST 2590 // Y90, the city
#define TRACKSTREAMER_ISLAND_LAST 2598
#define _TheWGridMaker ADDR(0xB40CB8) // WGridMaker*
#define _PostLoadFixupDisabled ADDR(0xA22148) // bool, SwitchZones sets it while unloading

inline void(__thiscall* TrackStreamer_UnactivateSection)(TrackStreamer* Streamer, TrackStreamingSection* Section) = (void(__thiscall*)(TrackStreamer*, TrackStreamingSection*))ADDR(0x736F60); // (0x7A2A20)
inline void(__cdecl* PostLoadFixup)() = (void(__cdecl*)())ADDR(0x640920);

extern bool TrackStreamer_KeepUnneededSections;
void __fastcall TrackStreamer_DetermineStreamingSections_Hook(void* TrackStreamer, void*);

inline int(__thiscall* TrackStreamer_GetMemoryPoolSize)(void* TrackStreamer) = (int(__thiscall*)(void*))ADDR(0x738290); // (0x7A43A0)

// TrackStreamer (PS3 symbols; PC and PS3 0x1F4..0x1FC, arcade 0x90 less)
#define TRACKSTREAMER_LOADING_BACKLOG 0x164             // float
#define TRACKSTREAMER_CURRENT_ZONE_OUT_OF_MEMORY 0x169  // bool
#define TRACKSTREAMER_CURRENT_ZONE_NAME 0x16C           // char[8]
#define TRACKSTREAMER_MEMORY_POOL 7                     // bCountFreeMemory pool (PS3)
