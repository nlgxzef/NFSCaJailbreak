#pragma once

#include "FEngHud.h"
#include "CameraAI.h"
#include "DALRacer.h"
#include "IPlayer.h"
#include "ISimable.h"
#include "IVehicle.h"
#include "Interfaces.h"
#include "Tachometer.h"

// [Debug] DebugCameras = 2: the HUD shows the watched car's info while the watch car camera (CameraAI.h) is on.
// HUD elements get their car from the player: IPlayer::GetSimable, directly or through the DAL (DALVehicle and DALRacer use the player index).
// Only while the elements below update, the first player's GetSimable gives the watched car. The elements that act on the game
// (countdown, race over message, pursuit, menu zones, pause input) keep the player's.

// HudElement vtables, slot 1: Update(IPlayer*). The tachometer's, leaderboard's and race information's are in PCFNGs.h
#define HEATMETER_VTABLE_UPDATE ADDR(0x8C33C8) // 0x575D10
#define NITROUS_VTABLE_UPDATE ADDR(0x8C3678)   // 0x57E200
#define WRONGWINDI_VTABLE_UPDATE ADDR(0x8C38DC) // 0x57EFF0

extern ISimable* HUDSimable;
extern void(__thiscall* Tachometer_Update_Original)(Tachometer* Element, IPlayer* Player);
void WatchCarHUD_Install(); // After the other HUD element hooks

// The watched car in place of the player's, until the end of the scope
struct WatchedCarScope
{
	WatchedCarScope(IPlayer* Player, bool NeedsRacer)
	{
		if (!Player || !GetNumPlayers() || Player != GetPlayer(0)) return;
		IVehicle* Vehicle = GetWatchedCar();
		if (!Vehicle || !Vehicle->GetAIVehiclePtr()) return; // The minimap uses the AI vehicle without checking
		HUDSimable = Vehicle->GetSimable();
		if (HUDSimable && NeedsRacer && !DALRacer_GetRacerInfo(0)) HUDSimable = nullptr; // Traffic and cops have no position or lap: the player's stay
	}
	~WatchedCarScope() { HUDSimable = nullptr; }
};
