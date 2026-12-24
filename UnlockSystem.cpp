#include "stdafx.h"
#include "UnlockSystem.h"
#include "ArcadePresets.h"
#include "Attrib.h"
#include "VideoSettings.h"
#include "DALFeVehicle.h"

// Windows' own check, the game's file system isn't up yet when this runs
bool HasCollectorsEditionFile()
{
	std::error_code Error;
	return std::filesystem::exists(GameDirectory / COLLECTORSEDITION_FILE, Error);
}

// PC UnlockSystem::IsCarUnlocked (0x4B1240) and GetCarID (0x4B11E0): bonus cars are unlocked by their preset, the rest by their collection name (FECarRecord::GetDebugName)
bool UnlockSystem_IsCarUnlocked(UnlockSystem* System, unsigned int Handle)
{
	UserProfile* Profile = GetUserProfile(0);
	FECarRecord* CarRecord = Profile ? FEPlayerCarDB_GetCarRecordByHandle(&Profile->mCarStable, Handle) : nullptr;
	if (!CarRecord) return false;
	if (CarRecord->FilterBits & ARCADEPRESETS_FILTER) return true; // Arcade Career unlocks these, only the unlocked ones are listed

	if (CarRecord->FilterBits & 8) return UnlockSystem_IsUnlocked(System, Handle);

	AttribInstance PVehicle(ATTRIB_CLASS_PVEHICLE, CarRecord->VehicleKey);
	if (!PVehicle.Collection) return false;
	char* CollectionName = PVehicle.Layout<PVehicleLayout>()->CollectionName;
	return CollectionName && UnlockSystem_IsUnlocked(System, bStringHash(CollectionName));
}

// 0x4AA8B3 (DALFeVehicle::GetInt, DAL 7003)
void __declspec(naked) DALFeVehicle_GetIsCarUnlockedCodeCave()
{
	_asm
	{
		push dword ptr [esp + 0x14] // Handle
		push dword ptr [esp + 0x14] // Value
		call DALFeVehicle_GetIsCarUnlocked
		push DALFEVEHICLE_GETINT_RETURN
		retn
	}
}
