#include "stdafx.h"
#include "ArcadePresets.h"
#include "ArcadeCareer.h"
#include "CustomStrings.h"
#include "DebugLog.h"
#include "UserProfile.h"
#include "Settings.h"
#include "CarSelectFilters.h"
#include "DALManager.h"
#include "FECarSelectStateManager.h"

// Car select categories, pad down goes forward and pad up back, wrapping: stock, career, my cars, bonus, custom, then Debug, crew member, Mazda car lot and Arcade Presets when on.
// GVR's steps (0x5C2670, 0x5A5980) only know the first five. Optional categories without cars are skipped: the car select would hide its car info and category (NO_CARS_IN_LIST).
static bool HasCars(DWORD Filter, WORD Category)
{
	UserProfile* Profile = GetUserProfile(0);
	if (!Profile) return false;
	for (FECarRecord& CarRecord : Profile->mCarStable.CarTable)
		if (CarRecord.Handle != 0xFFFFFFFF && (CarRecord.FilterBits & Category) && (CarRecord.FilterBits & Filter & 0xFFFF0000)) return true;
	return false;
}

static bool CarSelect_StepCategory(DWORD* StateManager, int Direction)
{
	DWORD& Filter = StateManager[FECARSELECTSTATEMANAGER_FILTER];
	ArcadePresets::Sync();

	WORD Ring[9];
	int Count = 0;
	for (WORD Category : { (WORD)1, (WORD)2, (WORD)4, (WORD)8, (WORD)0x10 }) Ring[Count++] = Category;
	if (CarSelectDebugCategory && HasCars(Filter, CARSELECT_FILTER_DEBUG)) Ring[Count++] = CARSELECT_FILTER_DEBUG;
	if (CarSelectCrewCategory && HasCars(Filter, CARSELECT_FILTER_CREW)) Ring[Count++] = CARSELECT_FILTER_CREW;
	if (CarSelectCarLotCategory && HasCars(Filter, CARSELECT_FILTER_CARLOT)) Ring[Count++] = CARSELECT_FILTER_CARLOT;
	if (ArcadeCareerEnabled && (ACArcadePresets || ArcadeCareer::GetCarSelectMode()) && ArcadePresets::NumRecords) Ring[Count++] = ARCADEPRESETS_FILTER; // CarSelection: the event area's cars

	int Index = 0;
	for (int i = 0; i < Count; i++)
		if (Ring[i] == (WORD)Filter) Index = i;
	Index = (Index + Direction + Count) % Count;

	Filter = (Filter & 0xFFFF0000) | Ring[Index];
	return FECarSelectStateManager_BuildCarList_Hook(StateManager, nullptr);
}

// 0x8C8CF0 (FECarSelectStateManager vtable, HandlePadUp): previous category
bool __fastcall FECarSelectStateManager_HandlePadUp_Hook(DWORD* StateManager, void*)
{
	int Mode = (int)StateManager[FECARSELECTSTATEMANAGER_MODE];
	if (Mode == 0 || Mode == 3 || Mode == 4) return FECarSelectStateManager_HandlePadUp(StateManager);
	if (ArcadeCareer::GetCarSelectMode() == 1) return false; // CarSelection List: only the event area's cars
	return CarSelect_StepCategory(StateManager, -1);
}

// 0x8C8C90 (FECarSelectStateManager vtable, HandlePadDown): next category
bool __fastcall FECarSelectStateManager_HandlePadDown_Hook(DWORD* StateManager, void*)
{
	int Mode = (int)StateManager[FECARSELECTSTATEMANAGER_MODE];
	if (Mode == 0 || Mode == 3 || Mode == 4) return false;
	if (ArcadeCareer::GetCarSelectMode() == 1) return false; // CarSelection List: only the event area's cars
	return CarSelect_StepCategory(StateManager, 1);
}

// 0x8C8D30 (FECarSelectStateManager vtable, BuildCarList): unlocks since the last list are added
bool __fastcall FECarSelectStateManager_BuildCarList_Hook(DWORD* StateManager, void*)
{
	ArcadePresets::Sync();
	return FECarSelectStateManager_BuildCarList(StateManager);
}

// 0x5C2637, 0x5C2737 (FECarSelectStateManager::InitFilter 0x5A4C60): PS3's filter, the current car's category
void __fastcall FECarSelectStateManager_InitFilter_Hook(DWORD* StateManager, void*)
{
	DWORD& Filter = StateManager[FECARSELECTSTATEMANAGER_FILTER];
	switch (StateManager[FECARSELECTSTATEMANAGER_MODE])
	{
	case 1:
	case 2:
	case 5:
	{
		Filter = CARSELECT_FILTER_STOCK;
		int Handle = -1;
		DALManager_GetInt((void*)_gTheDALManager, DAL_FEVEHICLE_QUICK_RACE_CAR_HANDLE, &Handle, -1, -1, -1);
		UserProfile* Profile = GetUserProfile(0);
		FECarRecord* CarRecord = Handle != -1 && Profile ? FEPlayerCarDB_GetCarRecordByHandle(&Profile->mCarStable, Handle) : nullptr;
		if (CarRecord)
		{
			switch ((WORD)CarRecord->FilterBits)
			{
			case CARSELECT_FILTER_STOCK:
			case CARSELECT_FILTER_CAREER:
			case CARSELECT_FILTER_MYCARS:
			case CARSELECT_FILTER_BONUS:
			case CARSELECT_FILTER_CUSTOM:
			case ARCADEPRESETS_FILTER: // Only listed with ArcadePresets on
				Filter = (WORD)CarRecord->FilterBits;
				break;
			case CARSELECT_FILTER_CREW:
			case CARSELECT_FILTER_CARLOT:
				Filter = CARSELECT_FILTER_CAREER;
				break;
			}
		}
		break;
	}
	case 3:
		Filter = CARSELECT_FILTER_CAREER;
		break;
	case 4:
		Filter = FeGarageMain_GetSafehouseType(*(void**)_FeGarageMain_spInstance) == FEGARAGEMAIN_SAFEHOUSE_CARLOT_MAZDA ? CARSELECT_FILTER_CARLOT : CARSELECT_FILTER_STOCK;
		break;
	default:
		Filter = CARSELECT_FILTER_STOCK;
		break;
	}
	Filter |= CARSELECT_FILTER_GAMEMODES;
}
