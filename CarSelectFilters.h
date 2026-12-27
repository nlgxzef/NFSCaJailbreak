#pragma once

#include "InGameFunctions.h"

// FECarSelectStateManager::InitFilter (PS3: 0x68EFE4, PC: inlined in Start).
// GVR ORs 0xF0168 into the filter: every category also matches bonus (8), debug (0x20), 0x40 and 0x100 cars,
// and FeCarSelect::RefreshFilterInfo gets no known category (no icon, no title), and pad up walks through mixed values.
// PS3 and PC: one category bit (the current car's) | 0xF0000 (every game mode); FECarRecord::MatchesFilter needs both words to match.
#define CARSELECT_INITFILTER_CALLS { ADDR(0x5C2637), ADDR(0x5C2737) }
#define CARSELECT_FILTER_GAMEMODES 0xF0000
#define CARSELECT_FILTER_STOCK 1
#define CARSELECT_FILTER_CAREER 2
#define CARSELECT_FILTER_MYCARS 4
#define CARSELECT_FILTER_BONUS 8
#define CARSELECT_FILTER_CUSTOM 0x10
#define CARSELECT_FILTER_CREW 0x40 // Shown in Career (PS3 InitFilter)
#define CARSELECT_FILTER_CARLOT 0x100 // Shown in Career; the Mazda car lot opens on it
#define FEGARAGEMAIN_SAFEHOUSE_CARLOT_MAZDA 7
#define _FeGarageMain_spInstance ADDR(0xA0BA6C)
inline int(__thiscall* FeGarageMain_GetSafehouseType)(void* GarageMain) = (int(__thiscall*)(void*))ADDR(0x5A08B0);
