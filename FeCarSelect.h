#pragma once

#include "MenuScreen.h"

#define FECARSELECT_BUILDCARLIST_GETCARHANDLE ADDR(0x5C2EDD) // DAL 7002 (car handle by index and filter)
#define FECARSELECT_BUILDCARLIST_REFRESHFILTERINFO ADDR(0x5C30B6)

#define FECARSELECT_FILTER_TITLE 204158386 // FeCarSelect package: the category's title

inline int(__thiscall* FeCarSelect_RefreshFilterInfo)(MenuScreen* Screen, unsigned int Filter) = (int(__thiscall*)(MenuScreen*, unsigned int))ADDR(0x5A2450);

bool __fastcall FECarSelect_GetCarHandle_Hook(void* DALManager, void*, int ValueID, int* Value, int Index, int Filter, int Arg3);

int __fastcall FeCarSelect_RefreshFilterInfo_Hook(MenuScreen* Screen, void*, unsigned int Filter);
