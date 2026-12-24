#include "stdafx.h"
#include "ArcadePresets.h"
#include "ArcadeCareer.h"
#include "CustomStrings.h"
#include "DebugLog.h"
#include "UserProfile.h"
#include "Settings.h"
#include "FECarSelectStateManager.h"
#include "PVehicle.h"
#include <unordered_map>

namespace ArcadePresets
{
	FECarRecord Records[ARCADEPRESETS_MAX];
	PresetCar* Presets[ARCADEPRESETS_MAX];
	FECustomizationRecord Customizations[ARCADEPRESETS_MAX];
	int NumRecords = 0;
	static std::vector<std::string> Names; // Unlocked presets the list was built from

	// Own handles: preset cars in the stable use their preset name hash (FEPlayerCarDB::CreateNewPresetCar), and the game looks those up to award cars
	static unsigned int GetHandle(const std::string& Name) { return FEHashUpper(("ARCADEPRESETS_" + Name).c_str()); }

	// The preset's upgrade levels, as FEPlayerCarDB::CreateNewPresetCar gives them to its customization record. False: the preset has none (stock).
	bool GetPresetPhysics(PresetCar* Preset, void* Package)
	{
		BYTE PVehicle[16], Upgraded[16], PresetPhysics[16]; // Attrib::Instance
		bool Found = false;
		PVehicle_Construct(PVehicle, (Hash)Preset->VehicleKey, 0);
		PresetPhysics_Construct(PresetPhysics, PresetPhysics_GetKey(Preset->PresetName), 0);
		if (*(void**)PresetPhysics)
		{
			PVehicle_Copy(Upgraded, PVehicle);
			if (PVehicle_ApplyPresetPhysics(Upgraded, PresetPhysics))
			{
				PVehicle_GetUpgradePackage(Upgraded, Package);
				Found = true;
			}
			else DebugLog("ArcadePresets: can't apply the physics presets of %s", Preset->PresetName);
			PVehicle_ReleaseUpgrades(Upgraded);
			PVehicle_Destruct(Upgraded);
		}
		PresetPhysics_Destruct(PresetPhysics);
		PVehicle_Destruct(PVehicle);
		return Found;
	}

	void SetUpgradePackage(void* VehicleCustomizations, Hash VehicleKey, void* Package)
	{
		BYTE PVehicle[16]; // Attrib::Instance
		PVehicle_Construct(PVehicle, VehicleKey, 0);
		if (PVehicle_ApplyUpgradePackage(PVehicle, Package)) VehicleCustomizations_ReadPhysics(VehicleCustomizations, PVehicle);
		else DebugLog("ArcadePresets: invalid upgrade package for %08X", VehicleKey);
		PVehicle_Destruct(PVehicle);
	}

	void SetPresetUpgrades(void* VehicleCustomizations, PresetCar* Preset)
	{
		BYTE Package[FECUSTOMIZATIONRECORD_PHYSICS_SIZE] = {};
		if (GetPresetPhysics(Preset, Package)) SetUpgradePackage(VehicleCustomizations, (Hash)Preset->VehicleKey, Package);
	}

	void Sync()
	{
		std::vector<std::string> Cars;
		ArcadeCareer::GetUnlockedPresetCars(Cars);
		if (Cars == Names) return;
		Names = Cars;

		NumRecords = 0;
		int WithPhysics = 0;
		for (auto& Name : Cars)
		{
			if (NumRecords >= ARCADEPRESETS_MAX) break;
			PresetCar* Preset = FindFEPresetCar(FEHashUpper(Name.c_str()));
			if (!Preset) continue;

			FECarRecord& CarRecord = Records[NumRecords];
			memset(&CarRecord, 0, sizeof(CarRecord));
			CarRecord.Handle = GetHandle(Name);
			CarRecord.FEKey = (Hash)Preset->FEKey; // Same as FEPlayerCarDB::CreateNewPresetCar
			CarRecord.VehicleKey = (Hash)Preset->VehicleKey;
			FECarRecord_Default(&CarRecord);
			CarRecord.FilterBits = 0xF0000 | ARCADEPRESETS_FILTER; // Every game mode, only the Arcade Presets category
			CarRecord.Customization = (BYTE)(ARCADEPRESETS_CUSTOMIZATION_FIRST + NumRecords);
			CarRecord.CareerHandle = 0xFF;

			// Its parts come from the preset (BuildRideForPlayer, WriteToGame), the record only keeps the upgrade levels
			FECustomizationRecord& Customization = Customizations[NumRecords];
			FECustomizationRecord_ConstructInStable(&Customization); // Empty part and vinyl lists: nothing in the stable's pools
			Customization.Handle = CarRecord.Customization;
			*(Hash*)((BYTE*)&Customization + FECUSTOMIZATIONRECORD_CARTYPE) = FECarRecord_GetType(&CarRecord);
			if (GetPresetPhysics(Preset, (BYTE*)&Customization + FECUSTOMIZATIONRECORD_PHYSICS)) WithPhysics++;

			Presets[NumRecords++] = Preset;
		}
		DebugLog("ArcadePresets: %d preset cars, %d with upgrade levels", NumRecords, WithPhysics);
	}

	int FindIndex(unsigned int Handle)
	{
		if (Handle == (unsigned int)-1) return -1;
		for (int i = 0; i < NumRecords; i++) if (Records[i].Handle == Handle) return i;
		return -1;
	}

	FECarRecord* Find(unsigned int Handle)
	{
		int Index = FindIndex(Handle);
		if (Index < 0 && Names.empty())
		{
			Sync(); // A saved handle looked up before the car select built the list
			Index = FindIndex(Handle);
		}
		return Index >= 0 ? &Records[Index] : nullptr;
	}

	const char* GetPresetName(unsigned int Handle)
	{
		int Index = FindIndex(Handle);
		return Index >= 0 ? Presets[Index]->PresetName : nullptr;
	}

	bool IsArcadePreset(FECarRecord* CarRecord) { return CarRecord >= Records && CarRecord < Records + ARCADEPRESETS_MAX; }

	int FindCustomizationIndex(unsigned int Handle)
	{
		Handle &= 0xFF;
		return Handle >= ARCADEPRESETS_CUSTOMIZATION_FIRST && (int)(Handle - ARCADEPRESETS_CUSTOMIZATION_FIRST) < NumRecords ? Handle - ARCADEPRESETS_CUSTOMIZATION_FIRST : -1;
	}

	int FindCustomizationIndex(FECustomizationRecord* Record)
	{
		return Record >= Customizations && Record < Customizations + NumRecords ? (int)(Record - Customizations) : -1;
	}

	// The first stock car of the stable, the profile's car in place of an Arcade Presets car
	unsigned int GetFallbackHandle(FEPlayerCarDB* CarDB)
	{
		for (FECarRecord& CarRecord : CarDB->CarTable)
			if (CarRecord.Handle != (unsigned int)-1 && (CarRecord.FilterBits & 0xF0000) && (CarRecord.FilterBits & 1)) return CarRecord.Handle;
		return FEPlayerCarDB_GetDefaultCar_Hook(CarDB);
	}
}



// 0x4800E2, 0x48C852, 0x4AC597 (0x480060, the profile's customization record by handle)
FECustomizationRecord* __stdcall GetCustomizationRecord_Hook(unsigned int Handle)
{
	FECustomizationRecord* Record = GetCustomizationRecord(Handle);
	if (Record) return Record;
	int Index = ArcadePresets::FindCustomizationIndex(Handle);
	return Index >= 0 ? &ArcadePresets::Customizations[Index] : nullptr;
}
