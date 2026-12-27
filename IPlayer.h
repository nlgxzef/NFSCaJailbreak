#pragma once

#include "Defines.h"
#include "UTLCOMIUnknown.h"

struct ISimable;

struct IPlayer : UTLCOMIUnknown
{
	ISimable* GetSimable() { return VCall<ISimable*>(this, 1); }
	float* GetPosition() { return VCall<float*>(this, 3); }
	int GetSettingsIndex() { return VCall<int>(this, 7); } // DAL player index
	int GetRenderPort() { return VCall<int>(this, 12); } // The player's EVIEW_ID (PC FEngHud::UpdateShake)
	float GetGameBreakerCharge() { return VCall<float>(this, 21); } // Speedbreaker charge, 0 to 1 (PS3 LocalPlayer vtable, PC DALVehicle::GetSpeedBreaker)
};

#define _IPlayer_ListStart ADDR(0xA684E4)        // IPlayer** ListableSet<IPlayer>::_ListStart
#define _IPlayer_Count ADDR(0xA684EC)            // int ListableSet<IPlayer>::_CurrElements

#define IPlayer_IHandle ADDR(0x402B00)           // PC: sub_405490

#define IPLAYER_VTABLE_GETSETTINGSINDEX 7 // DAL player index
