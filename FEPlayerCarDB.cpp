#include "stdafx.h"
#include "FEPlayerCarDB.h"
#include "DebugLog.h"
#include "Settings.h"
#include "ArcadePresets.h"
#include "ArcadeCareer.h"
#include "CustomStrings.h"
#include "UserProfile.h"
#include "Attrib.h"
#include "PVehicle.h"
#include "RideInfo.h"

FECarRecord* FEPlayerCarDB_CreateCarRecord(FEPlayerCarDB* CarDB, Hash FrontendKey, Hash PVehicleKey)
{
	FECarRecord* CarRecord = FEPlayerCarDB_CreateNewCarRecord(CarDB);
	if (CarRecord)
	{
		CarRecord->FEKey = FrontendKey;
		CarRecord->VehicleKey = PVehicleKey;
		FECarRecord_Default(CarRecord);
	}
	return CarRecord;
}

// Port of PC FEPlayerCarDB::Default (0x4D3F60).
// Arcade UserProfile::Default doesn't build the car stable, so the default car (DAL 7008) and quick race cars point to nothing.
void FEPlayerCarDB_Default(FEPlayerCarDB* CarDB)
{
	// Clear car, customization and career records
	for (FECarRecord& CarRecord : CarDB->CarTable)
		CarRecord.Handle = (unsigned int)-1;

	for (FECustomizationRecord& CustRecord : CarDB->Customizations)
	{
		CustRecord.Handle = 0xFF;
		FECustomizationRecord_Default(&CustRecord);
	}

	for (FECareerRecord& CareerRecord : CarDB->CareerRecords)
		CareerRecord.Handle = 0xFF;

	// Default quick race car
	FECarRecord* PresetCar = FEPlayerCarDB_CreateNewPresetCar(CarDB, FEHashUpper("carrera_grnp7"));
	if (PresetCar)
	{
		PresetCar->Handle = FECARRECORD_HANDLE_QUICKRACE_DEFAULT;
		PresetCar->FilterBits = 0xF0020;
	}

	void* Database = *(void**)_Attrib_Database;

	// Preset and skinned rides (bonus cars etc.)
	DWORD* FrontendClass = Attrib_Database_GetClass(Database, ATTRIB_CLASS_FRONTEND);
	if (FrontendClass)
	{
		for (Hash Key = Attrib_Class_GetFirstCollection(FrontendClass); Key; Key = Attrib_Class_GetNextCollection(FrontendClass, Key))
		{
			AttribInstance Ride(ATTRIB_CLASS_FRONTEND, Key);
			if (!Ride.Collection) continue;

			Hash ParentKey = Ride.GetParentKey();
			if (ParentKey != ATTRIB_COLLECTION_PRESETRIDES && ParentKey != ATTRIB_COLLECTION_SKINNEDRIDES) continue;

			int UnlockType = Ride.Get<int>(ATTRIB_FRONTEND_UNLOCKTYPE, 0);
			if (UnlockType == 3) continue;

			FECarRecord* CarRecord = nullptr;
			Hash PresetHash = Ride.Get<Hash>(ATTRIB_FRONTEND_PRESETHASH, 0);

			if (ParentKey == ATTRIB_COLLECTION_PRESETRIDES)
			{
				CarRecord = FEPlayerCarDB_CreateNewPresetCar(CarDB, PresetHash);
			}
			else
			{
				AttribRefSpec* PVehicleRefSpec = (AttribRefSpec*)Ride.GetPtr(ATTRIB_FRONTEND_PVEHICLE);
				if (!PVehicleRefSpec || !PVehicleRefSpec->mCollectionKey) continue;

				AttribInstance PVehicle(ATTRIB_CLASS_PVEHICLE, PVehicleRefSpec->mCollectionKey);
				if (!PVehicle.Collection) continue;

				// Skinned presets (CreateNewSkinnedCar) aren't ported, create them as stock cars
				CarRecord = FEPlayerCarDB_CreateCarRecord(CarDB, PVehicle.Layout<PVehicleLayout>()->frontend.mCollectionKey, PVehicleRefSpec->mCollectionKey);
			}

			if (CarRecord)
			{
				switch (UnlockType)
				{
				case 0: CarRecord->FilterBits = 8; break;
				case 1: CarRecord->FilterBits = 16; break;
				case 2: CarRecord->FilterBits = 264; break;
				}
				CarRecord->FilterBits |= 0xF0000;
			}
		}
	}

	// Stock cars
	DWORD* PVehicleClass = Attrib_Database_GetClass(Database, ATTRIB_CLASS_PVEHICLE);
	if (PVehicleClass)
	{
		for (Hash Key = Attrib_Class_GetFirstCollection(PVehicleClass); Key; Key = Attrib_Class_GetNextCollection(PVehicleClass, Key))
		{
			AttribInstance PVehicle(ATTRIB_CLASS_PVEHICLE, Key);
			if (PVehicle.Flags & 1) continue;

			Hash FrontendKey = PVehicle.Layout<PVehicleLayout>()->frontend.mCollectionKey;
			char* Model = PVehicle.Layout<PVehicleLayout>()->MODEL;
			bool ShowInFE = PVehicle.Get<BYTE>(ATTRIB_PVEHICLE_SHOWINFE, 0) != 0;

			if (ShowInFE && Model && *Model)
				FEPlayerCarDB_CreateCarRecord(CarDB, FrontendKey, Key);
		}
	}

}

FECarRecord* FEPlayerCarDB_FindCarRecordByHandle(FEPlayerCarDB* CarDB, DWORD Handle)
{
	for (FECarRecord& CarRecord : CarDB->CarTable)
	{
		if (CarRecord.Handle == Handle) return &CarRecord;
	}
	return nullptr;
}

// 0x4845C0 (FEPlayerCarDB::GetDefaultCar, used for DAL 7008)
// Arcade attributes set the default car to handle 0, which doesn't exist in the stable (record 0 is the quick race default car).
// Fall back to the quick race default car, or the first car in the stable.
DWORD __fastcall FEPlayerCarDB_GetDefaultCar_Hook(FEPlayerCarDB* CarDB)
{
	DWORD DefaultCar;
	{
		AttribInstance FrontendDefault(ATTRIB_CLASS_FRONTEND, ATTRIB_COLLECTION_FRONTEND_DEFAULT);
		DefaultCar = FrontendDefault.Layout<FrontendLayout>()->DefaultCarHandle;
	}

	if (!CarDB || FEPlayerCarDB_FindCarRecordByHandle(CarDB, DefaultCar)) return DefaultCar;
	if (FEPlayerCarDB_FindCarRecordByHandle(CarDB, FECARRECORD_HANDLE_QUICKRACE_DEFAULT)) return FECARRECORD_HANDLE_QUICKRACE_DEFAULT;

	for (FECarRecord& CarRecord : CarDB->CarTable)
	{
		if (CarRecord.Handle != (unsigned int)-1) return CarRecord.Handle;
	}

	return DefaultCar;
}

// 0x475C80 (FEPlayerCarDB::GetCarRecordByHandle): the stable, then the Arcade Presets list
FECarRecord* __fastcall FEPlayerCarDB_GetCarRecordByHandle_Hook(FEPlayerCarDB* CarDB, void*, unsigned int Handle)
{
	for (FECarRecord& CarRecord : CarDB->CarTable)
		if (CarRecord.Handle == Handle) return &CarRecord;
	return ArcadePresets::Find(Handle);
}

// 0x490D70 calls (FEPlayerCarDB::BuildRideForPlayer): an Arcade Presets car is built from its preset
void __fastcall FEPlayerCarDB_BuildRideForPlayer_Hook(FEPlayerCarDB* CarDB, void*, unsigned int Handle, int Player, void* Ride)
{
	int Index = FEPlayerCarDB_FindCarRecordByHandle(CarDB, Handle) ? -1 : ArcadePresets::FindIndex(Handle);
	if (Index < 0)
	{
		FEPlayerCarDB_BuildRideForPlayer(CarDB, Handle, Player, Ride);
		return;
	}

	// Like the original (RideInfo::Init, then the parts), with the parts from the preset.
	// Ride is a RideInfo (parts from +0x74), not RaceStarter's car with its customization record: copying the record here overwrote the parts.
	RideInfo_Init(Ride, FECarRecord_GetType(&ArcadePresets::Records[Index]), 0, 0, 0, 0);
	RideInfo_FillWithPreset(Ride, ArcadePresets::Presets[Index]);
}

// 0x476130 (FEPlayerCarDB::GetCustomizationRecordByHandle): the stable's records, then the Arcade Presets cars'
FECustomizationRecord* __fastcall FEPlayerCarDB_GetCustomizationRecordByHandle_Hook(FEPlayerCarDB* CarDB, void*, unsigned int Handle)
{
	Handle &= 0xFF;
	if (Handle < FEPLAYERCARDB_NUM_CUSTOMIZATIONS) return &CarDB->Customizations[Handle];
	int Index = ArcadePresets::FindCustomizationIndex(Handle);
	return Index >= 0 ? &ArcadePresets::Customizations[Index] : nullptr;
}

// 0x5BFC4D (0x4850D0, car select stats): looks the record up in the stable itself
bool __fastcall FEPlayerCarDB_WriteRecordIntoPhysics_Hook(FEPlayerCarDB* CarDB, void*, unsigned int Handle, void* PVehicle)
{
	if (FEPlayerCarDB_FindCarRecordByHandle(CarDB, Handle)) return FEPlayerCarDB_WriteRecordIntoPhysics(CarDB, Handle, PVehicle);
	FECarRecord* CarRecord = ArcadePresets::Find(Handle);
	int Index = CarRecord ? ArcadePresets::FindCustomizationIndex(CarRecord->Customization) : -1;
	if (Index < 0) return FEPlayerCarDB_WriteRecordIntoPhysics(CarDB, Handle, PVehicle);
	return PVehicle_ApplyUpgradePackage(PVehicle, (BYTE*)&ArcadePresets::Customizations[Index] + FECUSTOMIZATIONRECORD_PHYSICS);
}
