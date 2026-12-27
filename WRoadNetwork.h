#pragma once

#define _WRoadNetwork_NumSegments ADDR(0xB40C84) // int WRoadNetwork::fNumSegments (PC: 0xB77E84)
#define _WRoadNetwork_Nodes ADDR(0xB40CC8)       // WRoadNode* WRoadNetwork::fNodes (32 bytes each, PC: 0xB77EC8)
#define _WRoadNetwork_Segments ADDR(0xB40CCC)    // WRoadSegment* WRoadNetwork::fSegments (22 bytes each, flags word at +10)

// WRoadNetwork / WRoadNav
inline void(__thiscall* WRoadNetwork_ResetRaceRoute)(void* RoadNetwork) = (void(__thiscall*)(void*))ADDR(0x78F630); // PC: sub_810FD0
inline void(__thiscall* WRoadNetwork_FinishRaceRoute)(void* RoadNetwork) = (void(__thiscall*)(void*))ADDR(0x77A260); // PC: sub_7F6DD0
inline int(__thiscall* WRoadNetwork_FindUnmarkedShortcut)(void* RoadNetwork) = (int(__thiscall*)(void*))ADDR(0x773A40); // PC: sub_7EB1F0
