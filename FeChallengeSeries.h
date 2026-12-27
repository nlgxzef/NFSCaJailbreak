#pragma once

#include "ArcadeCareer.h"
#include "Defines.h"

inline void(__thiscall* FeChallengeSeries_RefreshHeader)(ArrayScroller* Scroller) = (void(__thiscall*)(ArrayScroller*))ADDR(0x5B9800);

inline void(__thiscall* FeChallengeSeries_RefreshChallengeList)(void* Screen) = (void(__thiscall*)(void*))ADDR(0x5B9710);
inline int(__thiscall* FeChallengeSeries_NotificationMessage)(void* Screen, Hash Message, void* Object, int Param1, int Param2) = (int(__thiscall*)(void*, Hash, void*, int, int))ADDR(0x59F020);

inline injector::hook_back<decltype(FeChallengeSeries_RefreshHeader)> hb_FeChallengeSeries_RefreshHeader;

void __fastcall FeChallengeSeries_RefreshHeader_Hook(ArrayScroller* Scroller);

inline injector::hook_back<decltype(FeChallengeSeries_RefreshChallengeList)> hb_FeChallengeSeries_RefreshChallengeList;
void __fastcall FeChallengeSeries_RefreshChallengeList_Hook(void* Screen, void*);
