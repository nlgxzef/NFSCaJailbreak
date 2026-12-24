#include "stdafx.h"
#include "ArcadePresets.h"
#include "ArcadeCareer.h"
#include "CustomStrings.h"
#include "DebugLog.h"
#include "UserProfile.h"
#include "Settings.h"
#include "FEPlayerCarDB.h"
#include "FECustomizationRecord.h"

// 0x4914D0 calls (FECustomizationRecord::WriteToGame, race start): an Arcade Presets car gets the preset's parts and its upgrade levels
void __fastcall FECustomizationRecord_WriteToGame_Hook(FECustomizationRecord* Record, void*, Hash VehicleKey, void* Customizations)
{
	int Index = ArcadePresets::FindCustomizationIndex(Record);
	if (Index < 0)
	{
		FECustomizationRecord_WriteToGame(Record, VehicleKey, Customizations);
		return;
	}

	FECustomizationRecord_Construct(Customizations);
	FECustomizationRecord_FillWithPreset(Customizations, ArcadePresets::Presets[Index]);
	ArcadePresets::SetUpgradePackage(Customizations, VehicleKey, (BYTE*)Record + FECUSTOMIZATIONRECORD_PHYSICS);
}
