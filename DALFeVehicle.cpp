#include "stdafx.h"
#include "ArcadePresets.h"
#include "ArcadeCareer.h"
#include "CustomStrings.h"
#include "DebugLog.h"
#include "UserProfile.h"
#include "Settings.h"
#include "UnlockSystem.h"
#include "Attrib.h"
#include "VideoSettings.h"
#include "DALFeVehicle.h"

// 0x4AA908, 0x4AA934, 0x4AA998 (DALFeVehicle::GetInt 7010, 7016, 7017): these look the car up in the stable themselves
bool __stdcall DALFeVehicle_GetNameHash_Hook(int* Value, unsigned int Handle)
{
	if (DALFeVehicle_GetNameHash(Value, Handle)) return true;
	int Index = ArcadePresets::FindIndex(Handle);
	if (Index < 0) return false;
	*Value = (int)FECarRecord_GetNameHash(&ArcadePresets::Records[Index]);
	return true;
}

bool __stdcall DALFeVehicle_GetCost_Hook(int* Value, unsigned int Handle)
{
	if (DALFeVehicle_GetCost(Value, Handle)) return true;
	int Index = ArcadePresets::FindIndex(Handle);
	if (Index < 0) return false;
	*Value = FECarRecord_GetCost(&ArcadePresets::Records[Index]);
	return true;
}

bool __stdcall DALFeVehicle_GetClassValue_Hook(int* Value, unsigned int Handle)
{
	if (DALFeVehicle_GetClassValue(Value, Handle)) return true;
	int Index = ArcadePresets::FindIndex(Handle);
	if (Index < 0) return false;
	AttribInstance PVehicle(ATTRIB_CLASS_PVEHICLE, ArcadePresets::Records[Index].VehicleKey);
	if (!PVehicle.Collection) return false;
	*Value = *(int*)(PVehicle.LayoutPtr + 44);
	return true;
}

// PC DALFeVehicle::GetIsCarUnlocked (0x4B3250)
bool __stdcall DALFeVehicle_GetIsCarUnlocked(int* Value, unsigned int Handle)
{
	UnlockSystem* System = *(UnlockSystem**)_UnlockSystem_sInstance;
	if (!System) return false;
	*Value = UnlockSystem_IsCarUnlocked(System, Handle);
	return *Value != 0;
}
