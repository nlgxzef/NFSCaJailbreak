#include "stdafx.h"
#include "PVehicle.h"
#include "DebugLog.h"
#include "GRaceStatus.h"
#include "FEngHud.h"
#include "InGameFunctions.h"
#include "DALIDs.h"
#include "Settings.h"
#include "Interfaces.h"
#include "ScreenPrintf.h"
#include "ArcadePresets.h"
#include "CodeCaves.h"
#include "DALManager.h"
#include "Game.h"
#include "VehicleRenderConn.h"
#include "LuaBindery.h"

// PC's EPerfectLaunch handler (0x685AE0): for a player's car, its render event and a PERFECT LAUNCH! flasher on that player's HUD
static void PerfectLaunch_Notify(PVehicle_IVehicle* Vehicle)
{
	ISimable* Simable = Vehicle->GetSimable();
	if (!Simable || !Simable->IsPlayer()) return;

	void* RenderConn = VehicleRenderConn_Find(Simable->GetWorldID());
	if (RenderConn) VehicleRenderConn_HandleEvent(RenderConn, VEHICLERENDERCONN_EVENT_PERFECTLAUNCH);

	IPlayer* Player = Simable->GetPlayer();
	if (!Player) return;
	void* Event = EventSys_Event_Allocate(36, 0);
	if (Event) EFlasherGeneric_EFlasherGeneric(Event, Player->GetSettingsIndex(), GetLocalizedString(LANGHASH_PERFECT_LAUNCH), 0, FLASHER_GENERIC_SCRIPT, 1, 1, 3);
}

// 0x680820 (PVehicle::Launch, PC: 0x6C60C0)
// PC's: only the player's car launches, and only when DoStaging measured revs in the launch range.
static void __fastcall PVehicle_Launch_Hook(PVehicle_IVehicle* Vehicle)
{
	PVehicleLaunchState& Launch = Vehicle->mPerfectLaunch;
	if (!Vehicle->mEngine || Launch.Time > 0.0f) return;

	if (Vehicle->mDriverClass != DRIVER_HUMAN)
	{
		Launch.Time = 0.0f;
		Launch.Amount = 0.0f;
	}
	else if (Launch.Amount > 0.0f)
	{
		Launch.Time = PVEHICLE_LAUNCH_TIME;
		DebugLog("PerfectLaunch: %.2f at %.0f rpm", Launch.Amount, Vehicle->mEngine->GetRPM());
		PerfectLaunch_Notify(Vehicle);
	}
}

void PVehicle_PerfectLaunch_Install()
{
	injector::WriteMemory(_PVehicle_IVehicle_vtable_Launch, PVehicle_Launch_Hook, true);
}

bool SetAllStagingAtGo; // Game_SetAllStaging(false) of a race without a rolling start is running

// 0x68C130 (PVehicle::SetVehicleOnGround, PC: 0x6D1100)
static void(__thiscall* PVehicle_SetVehicleOnGround)(IVehicle*, const float*, const float*) = (void(__thiscall*)(IVehicle*, const float*, const float*))ADDR(0x68C130);
static void __fastcall PVehicle_SetVehicleOnGround_Hook(IVehicle* Vehicle, void*, const float* Position, const float* Direction)
{
	if (SetAllStagingAtGo) return;
	PVehicle_SetVehicleOnGround(Vehicle, Position, Direction);
}

void PVehicle_NoResetAtGo_Install()
{
	injector::WriteMemory(_LuaBindery_Game_SetAllStaging, Game_SetAllStaging_Hook, true);
	injector::WriteMemory(_PVehicle_IVehicle_vtable_SetVehicleOnGround, PVehicle_SetVehicleOnGround_Hook, true);
}

// TEMPORARY: 0x8E3B28 (PVehicle::SetDriverStyle)
int __fastcall PVehicle_SetDriverStyle_Log(BYTE* Vehicle, void*, int Style)
{
	int EventType = -1;
	DALManager_GetInt((void*)_gTheDALManager, DAL_EVENT_TYPE, &EventType, -1, -1, -1);
	DebugLog("SetDriverStyle %d -> %d Caller=%08X EventType=%d", *(int*)(Vehicle + 148), Style, (DWORD)_ReturnAddress(), EventType);
	return hb_PVehicle_SetDriverStyle.fun(Vehicle, Style);
}
