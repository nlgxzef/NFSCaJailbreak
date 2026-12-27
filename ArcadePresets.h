#pragma once

#include "DALIDs.h"
#include "FEPlayerCarDB.h"
#include "CarSelectFilters.h"
#include "ArcadeCareer.h"
#include "Defines.h"
#include "FECarRecord.h"
#include "FECustomizationRecord.h"
#include "PresetCar.h"

// Arcade Presets car category: Arcade Career's unlocked preset cars in the car select.
// Their car records are a list of their own, outside the car stable (UserProfile::mCarStable), so the profile never saves them.
// Their customization records are in the ASI too (handles from 0x80), with only the preset's upgrade levels: parts would fill the stable's part and vinyl pools.
// The profile is saved with the first stock car in their place, so it never refers to them.
#define ARCADEPRESETS_FILTER 0x4000 // FECarRecord::FilterBits category bit (game: 1 stock, 2 career, 4 my cars, 8 bonus, 0x10 custom, 0x20 debug, 0x40, 0x80, 0x100)
#define ARCADEPRESETS_FILTER_FIRST 1 // Car select category before Arcade Presets (stock)
#define ARCADEPRESETS_FILTER_LAST 0x10 // Car select category after Arcade Presets (custom; GVR's pad up wraps stock to custom)
#define ARCADEPRESETS_CUSTOMIZATION_FIRST 0x80 // Customization record handles (the stable's are 0 to 0x4B, 0xFF is none)
#define ARCADEPRESETS_MAX (0xFF - ARCADEPRESETS_CUSTOMIZATION_FIRST)
#define VEHICLECUSTOMIZATIONS_SIZE 0x42C // The ride's customization (FECUSTOMIZATIONRECORD_SIZE)

#define GETCUSTOMIZATIONRECORD_CALLS { ADDR(0x4800E2), ADDR(0x48C852), ADDR(0x4AC597) } // 0x480060: the profile's record by handle
inline FECustomizationRecord*(__stdcall* GetCustomizationRecord)(unsigned int Handle) = (FECustomizationRecord*(__stdcall*)(unsigned int))ADDR(0x480060);

// Preset upgrade levels (FEPlayerCarDB::CreateNewPresetCar 0x4A7C93): a collection per preset name in class 0x27E73952
inline Hash(__cdecl* PresetPhysics_GetKey)(const char* PresetName) = (Hash(__cdecl*)(const char*))ADDR(0x44E5E0);
inline void(__thiscall* PresetPhysics_Construct)(void* Instance, Hash Key, int Arg) = (void(__thiscall*)(void*, Hash, int))ADDR(0x4844C0);
inline void(__thiscall* PresetPhysics_Destruct)(void* Instance) = (void(__thiscall*)(void*))ADDR(0x475600);
inline void(__thiscall* VehicleCustomizations_ReadPhysics)(void* Customizations, void* PVehicle) = (void(__thiscall*)(void*, void*))ADDR(0x741890);

#define CARSELECT_FILTER_DEBUG 0x20 // Debug category: FeCarSelect::RefreshFilterInfo has its title and icon, GVR's category steps skip it
#define STRING_COMMON_LOCATION_CARLOT 0x95CF3244 // "Car Lot" (GLOBAL): the Mazda car lot category's title (RefreshFilterInfo has none for CARSELECT_FILTER_CARLOT)
#define STRING_MENU_QUICKRACE_OPTIONS_WINGMEN 0x296F3D0A // "Crew member" (FRONTEND): the crew member category's title (RefreshFilterInfo has none for CARSELECT_FILTER_CREW)
#define MSG_FECARSELECT_HIDE_FILTER 1410712561 // FeCarSelect package message: hides the category arrows, icon and title (FeCarSelect::Setup 0x5A2170 sends it for the career car select and the car lot)

namespace ArcadePresets
{
	void Sync(); // Rebuilds the list from Arcade Career's unlocks
	bool GetPresetPhysics(PresetCar* Preset, void* Package); // The preset's upgrade levels (FECUSTOMIZATIONRECORD_PHYSICS_SIZE bytes); false: none
	void SetUpgradePackage(void* Customizations, Hash VehicleKey, void* Package); // VehicleCustomizations' upgrade levels from a package, as FECustomizationRecord::WriteToGame sets them
	void SetPresetUpgrades(void* Customizations, PresetCar* Preset); // VehicleCustomizations filled from a preset gets its upgrade levels too
	const char* GetPresetName(unsigned int Handle); // The preset of an Arcade Presets car handle, or null
	bool IsArcadePreset(FECarRecord* CarRecord);
	extern int NumRecords;
	extern FECarRecord Records[ARCADEPRESETS_MAX];
	extern PresetCar* Presets[ARCADEPRESETS_MAX];
	extern FECustomizationRecord Customizations[ARCADEPRESETS_MAX];
	int FindIndex(unsigned int Handle);
	int FindCustomizationIndex(unsigned int Handle);
	int FindCustomizationIndex(FECustomizationRecord* Record);
	unsigned int GetFallbackHandle(FEPlayerCarDB* CarDB);
	FECarRecord* Find(unsigned int Handle);
}

FECustomizationRecord* __stdcall GetCustomizationRecord_Hook(unsigned int Handle);
