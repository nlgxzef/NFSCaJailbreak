#include "stdafx.h"
#include "ArcadePresets.h"
#include "ArcadeCareer.h"
#include "CustomStrings.h"
#include "DebugLog.h"
#include "UserProfile.h"
#include "Settings.h"
#include "FEPlayerCarDB.h"
#include "FECarRecord.h"

// 0x4ABD0D (DALFeVehicle::GetInt): an Arcade Presets car has no customization record (0x48C5E0 would read address 0)
bool __stdcall FECarRecord_IsStockPhysics_Hook(FECarRecord* CarRecord)
{
	if (ArcadePresets::IsArcadePreset(CarRecord) || (CarRecord && CarRecord->Customization > 0x4B)) return false;
	return FECarRecord_IsStockPhysics(CarRecord);
}
