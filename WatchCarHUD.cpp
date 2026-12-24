#include "stdafx.h"
#include "WatchCarHUD.h"
#include "CameraAI.h"
#include "PCFNGs.h"
#include "DALRacer.h"
#include "LeaderBoard.h"
#include "LocalPlayer.h"
#include "Minimap.h"
#include "RaceInformation.h"
#include "Tachometer.h"

ISimable* HUDSimable = nullptr; // The watched car, only while a HUD element updates


template <DWORD Slot, bool NeedsRacer>
struct ElementHook
{
	static inline void(__thiscall* Original)(HudElement* Element, IPlayer* Player);

	static void __fastcall Update(HudElement* Element, void*, IPlayer* Player)
	{
		WatchedCarScope Scope(Player, NeedsRacer);
		Original(Element, Player);
	}

	static void Install()
	{
		Original = injector::ReadMemory<decltype(Original)>(Slot, true);
		injector::WriteMemory(Slot, Update, true);
	}
};

void(__thiscall* Tachometer_Update_Original)(Tachometer* Element, IPlayer* Player);

void WatchCarHUD_Install()
{
	for (DWORD Slot : LocalPlayer_GetSimable_Slots) injector::WriteMemory(Slot, LocalPlayer_GetSimable_Hook, true);

	Tachometer_Update_Original = injector::ReadMemory<decltype(Tachometer_Update_Original)>(TACHOMETER_VTABLE_UPDATE, true);
	injector::WriteMemory(TACHOMETER_VTABLE_UPDATE, Tachometer_WatchCar_Hook, true);
	ElementHook<HEATMETER_VTABLE_UPDATE, false>::Install();
	ElementHook<NITROUS_VTABLE_UPDATE, false>::Install();
	ElementHook<WRONGWINDI_VTABLE_UPDATE, false>::Install();
	ElementHook<RACEINFORMATION_VTABLE_UPDATE, true>::Install();
	ElementHook<LEADERBOARD_VTABLE_UPDATE, true>::Install();

	hb_Minimap_Update.fun = injector::MakeCALL(MINIMAP_UPDATE_CALL, Minimap_Update_Hook, true).get();
	hb_Minimap_UpdateAiRacerElements.fun = injector::MakeCALL(MINIMAP_UPDATE_AIRACERELEMENTS_CALL, Minimap_UpdateAiRacerElements_Hook, true).get();
}
