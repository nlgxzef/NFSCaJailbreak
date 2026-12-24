#include "stdafx.h"
#include <random>
#include "CodeCaves.h"
#include "DALIDs.h"
#include "ArcadeCareer.h"
#include "CustomStrings.h"
#include "Settings.h"
#include "UserProfile.h"
#include "VideoSettings.h"
#include "DebugLog.h"
#include "ScreenPrintf.h"
#include "PCFNGs.h"
#include "ArcadePresets.h"
#include "Game.h"
#include "GRaceStatus.h"
#include "GvrCheckpointManager.h"
#include "MemcardManager.h"
#include "CarSelectFilters.h"
#include "RaceStarter.h"
#include "RideInfo.h"

// 0x747935 (RaceStarter::StartRace): the event's laps, traffic and number of opponents, the AI difficulty and catch up (random preset cars differ, catch up lets the AI keep up)
void __fastcall RaceStarter_SetStartupRace_Hook(void* RaceDatabase, void*, GRaceParameters* CustomRace, int Context)
{
	ArcadeCareer::ResetCheckpointLaps(); // A new race: the last race's GVR laps don't apply
	if (CustomRace && ArcadeCareer::RaceEvent >= 0 && ArcadeCareer::RaceRulesApplied)
	{
		ArcadeCareerEvent& Event = ArcadeCareer::Events[ArcadeCareer::RaceEvent];
		if (ACEventLaps && Event.Laps > 0 && GRaceParameters_GetIsLoopingRace(CustomRace)) GRaceCustom_SetNumLaps(CustomRace, Event.Laps);
		static std::mt19937 Random(std::random_device{}());
		auto RandomInt = [](int Min, int Max) { return std::uniform_int_distribution<int>(Min, Max)(Random); };

		if (ACEventTraffic == ACEVENT_ON) GRaceCustom_SetTrafficDensity(CustomRace, ArcadeCareer::TrafficDensities[Event.Traffic]);
		else if (ACEventTraffic == ACEVENT_RANDOM) GRaceCustom_SetTrafficDensity(CustomRace, ArcadeCareer::TrafficDensities[RandomInt(0, 3)]);

		// More opponents than the race's list of characters reuse the list from its start (GRaceParameters_GetOpponentChar_Hook)
		if (ACEventOpponents == ACEVENT_ON) GRaceCustom_SetNumOpponents(CustomRace, Event.NumAI);
		else if (ACEventOpponents > ACEVENT_ON) GRaceCustom_SetNumOpponents(CustomRace, ACEventOpponents);
		else if (ACEventOpponents < 0) GRaceCustom_SetNumOpponents(CustomRace, RandomInt(1, -ACEventOpponents));

		if (ACDifficulty == ACDIFFICULTY_RANDOM) GRaceCustom_SetDifficulty(CustomRace, RandomInt(0, 2));
		else if (ACDifficulty >= 0) GRaceCustom_SetDifficulty(CustomRace, ACDifficulty);
		if (ACCatchUp == ACCATCHUP_RANDOM) GRaceCustom_SetCatchUp(CustomRace, RandomInt(0, 1) != 0);
		else if (ACCatchUp >= 0) GRaceCustom_SetCatchUp(CustomRace, ACCatchUp != 0);
	}

	hb_RaceStarter_SetStartupRace.fun(RaceDatabase, CustomRace, Context);
}

// 0x707F42, 0x708114 (RaceStarter): the player gets the Arcade Career event's preset car
void __cdecl RaceStarter_SetPlayerCar_Hook(DWORD* RideInfo)
{
	hb_RaceStarter_SetPlayerCar.fun(RideInfo);

	if (ArcadeCareer::UsesQuickRaceCar())
	{
		// No car type: QuickGame::CreateCars builds the quick race car (DAL_FEVEHICLE_QUICK_RACE_CAR_HANDLE) the car select set
		RideInfo[RIDEINFO_CARTYPE] = 0;
		RideInfo[RIDEINFO_CUSTOMIZATION] = 0;
		return;
	}

	PresetCar* Preset = ArcadeCareer::GetRaceCar();
	if (!Preset) return;

	// Same as the game's preset ride path
	RideInfo[RIDEINFO_CARTYPE] = (Hash)Preset->VehicleKey;
	BYTE Record[FECUSTOMIZATIONRECORD_SIZE];
	FECustomizationRecord_Construct(Record);
	FECustomizationRecord_FillWithPreset(Record, Preset);
	ArcadePresets::SetPresetUpgrades(Record, Preset); // The preset's upgrade levels, as a preset car in the stable has them
	memcpy(RideInfo + RIDEINFO_RECORD, Record, FECUSTOMIZATIONRECORD_SIZE);
	RideInfo[RIDEINFO_CUSTOMIZATION] = (DWORD)(RideInfo + RIDEINFO_RECORD);
	DebugLog("ArcadeCareer: player car %s (%s)", Preset->PresetName, Preset->CarTypeName);
}
