#include "stdafx.h"
#include "DALVehicle.h"
#include "PCFNGs.h"
#include "InGameFunctions.h"
#include "Settings.h"
#include "DebugLog.h"
#include "UserProfile.h"
#include "ArcadeCareer.h"
#include "CustomStrings.h"
#include "Interfaces.h"
#include "ScreenPrintf.h"
#include "GlobalVariables.h"
#include "IPlayer.h"
#include "DALManager.h"

// 0x4A2AB6 (DALVehicle::GetInt, case 2033)
// GVR always returns 0 for "speedbreaker enabled", the cabinet has no speedbreaker button. Restore PC's DALVehicle::GetIsSpeedBreakerEnabled (PC: 0x4A9E40).
bool __stdcall DALVehicle_GetIsSpeedBreakerEnabled(int* Value, int /*PlayerNum*/)
{
	*Value = 1;

	int EventType = 0;
	DALManager_GetInt((void*)_gTheDALManager, DAL_EVENT_TYPE, &EventType, -1, -1, -1);
	if (EventType == 9 || EventType == 5 || EventType == 6) *Value = 0;

	int EventIsOnline = 0;
	DALManager_GetInt((void*)_gTheDALManager, DAL_EVENT_IS_ONLINE, &EventIsOnline, -1, -1, -1);
	if (EventIsOnline) *Value = 0;

	return true;
}

void __declspec(naked) DALVehicle_GetInt_SpeedBreakerCodeCave()
{
	_asm
	{
		mov edx, [esp + 0x14] // Value
		push edi // PlayerNum
		push edx
		call DALVehicle_GetIsSpeedBreakerEnabled
		pop edi
		pop esi
		pop ebx
		retn 0x14
	}
}

// 0x8B0DD0 (DALVehicle vtable, GetFloat): DAL 2008, the speedbreaker charge GVR removed (PC: DALVehicle::GetSpeedBreaker 0x4B6870)
bool __fastcall DALVehicle_GetFloat_Hook(void* DAL, void*, int ValueID, float* Value, int Arg1, int Arg2, int Arg3)
{
	if (ValueID != DAL_VEHICLE_SPEED_BREAKER) return hb_DALVehicle_GetFloat.fun(DAL, ValueID, Value, Arg1, Arg2, Arg3);

	int Type = 0;
	DALManager_GetInt((void*)_gTheDALManager, DAL_EVENT_TYPE, &Type, -1, -1, -1);
	if (Type == 5 || Type == 6 || Type == 9) return false; // Drift and touge races: no speedbreaker (PC GetIsSpeedBreakerEnabled)
	int Count = *(int*)_IPlayer_Count;
	for (int i = 0; i < Count; i++)
	{
		IPlayer* Player = GetPlayer(i);
		if (Player && Player->GetSettingsIndex() == Arg1)
		{
			*Value = Player->GetGameBreakerCharge();
			return true;
		}
	}
	return false;
}
