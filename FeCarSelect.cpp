#include "stdafx.h"
#include "ArcadePresets.h"
#include "ArcadeCareer.h"
#include "CustomStrings.h"
#include "DebugLog.h"
#include "UserProfile.h"
#include "Settings.h"
#include "DALManager.h"
#include "FeCarSelect.h"

// 0x5C2EDD (BuildCarList, DAL 7002): the Arcade Presets category lists the Arcade Presets cars instead of the stable's
bool __fastcall FECarSelect_GetCarHandle_Hook(void* DALManager, void*, int ValueID, int* Value, int Index, int Filter, int Arg3)
{
	if (ValueID != DAL_FEVEHICLE_CAR_HANDLE_BY_INDEX || (WORD)Filter != ARCADEPRESETS_FILTER) return DALManager_GetInt(DALManager, ValueID, Value, Index, Filter, Arg3);
	if (Index < 0 || Index >= ArcadePresets::NumRecords || !(ArcadePresets::Records[Index].FilterBits & Filter & 0xFFFF0000)) return false;
	*Value = (int)ArcadePresets::Records[Index].Handle;
	return true;
}

// 0x5C30B6 (BuildCarList, FeCarSelect::RefreshFilterInfo): the category's icon and title
int __fastcall FeCarSelect_RefreshFilterInfo_Hook(MenuScreen* Screen, void*, unsigned int Filter)
{
	// CarSelection List: no other categories, hide the category switcher like the career car select does
	if (ArcadeCareer::GetCarSelectMode() == 1) FEngQueuePackageMessage(*(void**)_FEngManager, MSG_FECARSELECT_HIDE_FILTER, Screen->PackageFilename, 0);

	if (Filter == CARSELECT_FILTER_CREW)
	{
		int Result = FeCarSelect_RefreshFilterInfo(Screen, CARSELECT_FILTER_CAREER); // Career's icon: crew member cars are career cars
		FEngPrintf(Screen->PackageFilename, FECARSELECT_FILTER_TITLE, "%s", GetLocalizedString_Hook(STRING_MENU_QUICKRACE_OPTIONS_WINGMEN));
		return Result;
	}
	if (Filter == CARSELECT_FILTER_CARLOT)
	{
		int Result = FeCarSelect_RefreshFilterInfo(Screen, CARSELECT_FILTER_BONUS); // Bonus's icon: car lot cars are bonus cars too (0x108)
		FEngPrintf(Screen->PackageFilename, FECARSELECT_FILTER_TITLE, "%s", GetLocalizedString_Hook(STRING_COMMON_LOCATION_CARLOT));
		return Result;
	}
	if (Filter != ARCADEPRESETS_FILTER) return FeCarSelect_RefreshFilterInfo(Screen, Filter);

	int Result = FeCarSelect_RefreshFilterInfo(Screen, ARCADEPRESETS_FILTER_LAST); // Custom's icon
	FEngPrintf(Screen->PackageFilename, FECARSELECT_FILTER_TITLE, "%s", GetLocalizedString_Hook(GetCustomStringHash("GVR_ARCADE_PRESETS")));
	return Result;
}
