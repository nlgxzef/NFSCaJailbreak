#include "stdafx.h"
#include "DriftScoring.h"
#include "GRaceStatus.h"
#include "GlobalVariables.h"
#include "Settings.h"
#include "Game.h"
#include "FEngHud.h"
#include "PVehicle.h"
#include "CodeCaves.h"
#include "ArcadeCareer.h"
#include "DebugLog.h"
#include "IVehicleAI.h"

static void ShowDriftWarning(Hash Label)
{
	IPlayer* Player = (IPlayer*)Game_GetFirstPlayer(1);
	void* Event = Player ? EventSys_Event_Allocate(36, 0) : nullptr;
	if (Event) EFlasherGeneric_EFlasherGeneric(Event, Player->GetSettingsIndex(), GetLocalizedString(Label), 0, FLASHER_GENERIC_SCRIPT, 1, 1, 3);
}

// PC's "too slow" check: mExpectedDistanceCompleted moves on at 7 m/s and the car mustn't fall too far behind it
static void UpdateTooSlow(DriftScoring* Scoring, float DeltaTime, float Driven)
{
	Scoring->mExpectedDistanceCompleted += DeltaTime * DRIFTSCORING_EXPECTED_SPEED;
	if (Driven >= Scoring->mExpectedDistanceCompleted)
	{
		Scoring->mPreviousWarningState = 0;
		Scoring->mExpectedDistanceCompleted = Driven;
		return;
	}

	float Behind = Scoring->mExpectedDistanceCompleted - Driven;
	int Warning = Behind >= DRIFTSCORING_TOO_SLOW ? 3 : Behind >= DRIFTSCORING_WARNING_2 ? 2 : Behind >= DRIFTSCORING_WARNING_1 ? 1 : 0;
	if (Scoring->mPreviousWarningState < Warning)
	{
		if (Warning == 1) ShowDriftWarning(LANGHASH_DRIFT_WARNING_1);
		else if (Warning == 2) ShowDriftWarning(LANGHASH_DRIFT_WARNING_2);
		else if (Warning == 3)
		{
			Scoring->mStatus = DRIFTSCORINGSTATUS_TOO_SLOW;
			DriftScoring_Finalize(Scoring);
		}
	}
	Scoring->mPreviousWarningState = Warning;
}

// 0x6B3417 (SuspensionRacer::TuneWheelParams): DriftScoring::UpdateScore, then PC's IVehicleAI block (PC DriftScoring::UpdateScore 0x6BEA8E)
static void __fastcall DriftScoring_UpdateScore_Hook(DriftScoring* Scoring, void*, float* DeltaTime, float* DriftValue, IVehicle* Vehicle, int* NumberOfWheelsOnBand, bool* WrongWay)
{
	bool Finalized = Scoring->mFinalized; // PC returns before the block too
	((void(__thiscall*)(DriftScoring*, float*, float*, IVehicle*, int*, bool*))DRIFTSCORING_UPDATESCORE)(Scoring, DeltaTime, DriftValue, Vehicle, NumberOfWheelsOnBand, WrongWay);
	if (Finalized || !Vehicle) return;

	GRaceStatus* RaceStatus = GetRaceStatus();
	IVehicleAI* AI = (IVehicleAI*)Vehicle->Find(IVehicleAI_IHandle);
	if (!RaceStatus || !AI || RaceStatus->fRaceLength <= 0.0f) return;

	float RaceLength = RaceStatus->fRaceLength;
	float Actual = AI->GetPercentRaceComplete();
	float Previous = Scoring->mPercentRaceComplete;

	// A new event or a restart: DriftScoring::Reset (PC: Lua's Game.DriftResetScore) zeroes these, but GVR only runs it with DriftOpponents or PlayerName
	static GRaceParameters* LastRace;
	static float LastRaceTime;
	float RaceTime = (float)GRaceStatus_GetRaceTime(RaceStatus);
	if (RaceStatus->mRaceParms != LastRace || RaceTime < LastRaceTime || Actual < Previous - DRIFTSCORING_NEW_RUN_PERCENT)
	{
		Previous = Actual;
		Scoring->mPercentRaceComplete = Actual;
		Scoring->mExpectedDistanceCompleted = Actual * RaceLength * 0.01f;
		Scoring->mPreviousWarningState = 0;
		Scoring->mDriftedDistanceWithoutHittingAWall = 0.0f;
	}
	LastRace = RaceStatus->mRaceParms;
	LastRaceTime = RaceTime;
	Scoring->mPercentRaceComplete = max(Actual, Previous - *DeltaTime / RaceLength * DRIFTSCORING_PROGRESS_DECAY);

	if (Scoring->mWasDrifting) // UpdateScore stores whether the car drifted this frame
	{
		float Gained = (Scoring->mPercentRaceComplete - Previous) * RaceLength * 0.01f;
		if (CanyonDriftMultiplier && Gained > 0.0f && fabsf(Vehicle->GetSpeed()) > DRIFTSCORING_MIN_SPEED) Scoring->mDriftedDistanceWithoutHittingAWall += Gained;
	}

	float Driven = Scoring->mPercentRaceComplete * RaceLength * 0.01f;
	if (DriftTooSlow) UpdateTooSlow(Scoring, *DeltaTime, Driven);
	else Scoring->mExpectedDistanceCompleted = Driven; // PS3's Tweak_DriftDeactivateTimeLimit
}

void InstallDriftScoring()
{
	if (CanyonDriftMultiplier || DriftTooSlow) injector::MakeCALL(DRIFTSCORING_UPDATESCORE_CALL, DriftScoring_UpdateScore_Hook, true);
}

void __fastcall DriftScoring_AddPlayer_Hook(void* DriftScoring, void*, int Index, const char*, int Type) // The profile name is replaced
{
	((void(__thiscall*)(void*, int, const char*, int))DRIFTSCORING_ADDRACER)(DriftScoring, Index, GetPlayerName_Hook(), Type);
}
