#pragma once

#include "InGameFunctions.h"
#include "FEObject.h"

// --- Event ID on the world map ([Debug] ShowEventID) ---
// WorldMapMain.fng has an EVENT_ID text in the top right corner, the WorldMap constructor hides it and nothing fills it

#define WORLDMAP_PACKAGE "WorldMapMain.fng"
#define FEOBJECT_EVENT_ID 0x39F35F28 // EVENT_ID (WorldMapMain.fng)
#define WORLDMAP_SETINFOGROUPDATA_TRACKMAP ADDR(0x560401) // WorldMap::SetInfoGroupData: push eax (event ID from DALWorldMap::GetString); push "TRACK_MAP_%s" (PC 0x5B8AA2)
enum : DWORD { WORLDMAP_SETINFOGROUPDATA_TRACKMAP_EXIT = ADDR(0x560407) };
enum : DWORD { _aTrackMapS = ADDR(0x8C0DE8) }; // "TRACK_MAP_%s"

inline void(__thiscall* WorldMap_SetInfoGroupData)(void* WorldMap) = (void(__thiscall*)(void*))ADDR(0x55F7C0); // (0x5B7E40)
inline injector::hook_back<decltype(WorldMap_SetInfoGroupData)> hb_WorldMap_SetInfoGroupData;
inline const GameAddress WorldMap_SetInfoGroupData_Calls[] =
{
	0x56077C, // WorldMap::FilterEventTypes
	0x5608A2,
	0x569C9F,
	0x569FD1, // WorldMap::SetupTrackPreviewStreamingData
	0x5731D2, // WorldMap::SetQuickListInFocus
};
void __fastcall WorldMap_SetInfoGroupData_Hook(void* WorldMap, void*);
void WorldMap_SetInfoGroupData_EventIDCodeCave();
