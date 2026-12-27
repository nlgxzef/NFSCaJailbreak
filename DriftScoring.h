#pragma once

#include "Interfaces.h"

// DriftScoring (PS3 symbols, PC/arcade layout)
struct DriftScoring
{
	bool mSpanOut;
	bool mHitAWall;
	bool mDriftScoringEngaged;
	bool mFinalized;
	bool mInDriftSection;
	bool mInDriftSectionEntry;
	bool mWasDrifting; // UpdateScore: drifting this frame
	bool mUseSectionsInDrift;
	bool mSimulatingAI;
	bool mWallNotHitBonusAwarded;
	bool mTwoPlayers;
	int mCurrentSectionIndex;
	int mCurrentLapIndex;
	int mNumWheelsInBonusZone;
	int mDriftDirection; // eDriftDirection
	int mPreviousWarningState; // eWarningState
	int mStatus; // DriftScoringStatus
	int mCurrentPlayer; // DrifterID
	int mLastAddedRemoteID;
	int mLastAddedAIID;
	int mLastAddedLocalPlayerID;
	float mTimeSinceLastDirectionChange;
	float mCountDownAfterHitAWall;
	float mCountDownAfterSpanOut;
	float mCountDownAfterBonusMultiplierWon;
	float mTimeSinceDriftDisengaged;
	float mCurrentSectionEntryBonusMultiplier;
	float mLastCollisionForce;
	float mExpectedDistanceCompleted;
	float mPercentRaceComplete;
	float mPercentRaceCompleteAtLastWallHit; // DriftScoring::ResetCurrentDriftChain (0x6506A0) sets it on a wall hit
	float mDriftedDistanceWithoutHittingAWall; // Canyon drift multiplier: 1 + meters / 60, up to 20 (GetCurrentMultiplier 0x649E20, PC 0x6AB900)
	float mLastPosition[3];
	// eastl::list<DriftChainInfo> mDriftChains at 0x6C, then the maps and the DriftRaceReport
};
static_assert(offsetof(DriftScoring, mCurrentSectionEntryBonusMultiplier) == 0x48);
static_assert(offsetof(DriftScoring, mPercentRaceComplete) == 0x54);
static_assert(offsetof(DriftScoring, mDriftedDistanceWithoutHittingAWall) == 0x5C);
static_assert(offsetof(DriftScoring, mLastPosition) == 0x60);

// GVR's DriftScoring::UpdateScore (0x6594C0) dropped PC's IVehicleAI block (PC 0x6BEA8E, PS3 0x43CD38):
// [Race] CanyonDriftMultiplier: mDriftedDistanceWithoutHittingAWall stays 0, so the canyon drift (race type 12) multiplier stays x1.
// [Race] DriftTooSlow: mExpectedDistanceCompleted moves on at 7 m/s; falling 60 / 90 / 125 m behind it shows "too slow" warnings, then the
// event ends (mStatus 2, DALRacer::GetDriftWasTooSlow). PS3 can turn this off with its debug menu tweak Tweak_DriftDeactivateTimeLimit
// (bss bool, off by default): mExpectedDistanceCompleted then just follows the car.
#define DRIFTSCORING_UPDATESCORE ADDR(0x6594C0) // thiscall (float* DeltaTime, float* DriftValue, IVehicle*, int* NumberOfWheelsOnBand, bool* WrongWay)
#define DRIFTSCORING_UPDATESCORE_CALL ADDR(0x6B3417) // SuspensionRacer::TuneWheelParams
#define DRIFTSCORING_PROGRESS_DECAY 700.0f // PC flt_9E3848: mPercentRaceComplete can fall back by 7 m/s (percent * race length * 0.01)
#define DRIFTSCORING_MIN_SPEED 15.0f // PC flt_9E2A14: m/s
#define DRIFTSCORING_EXPECTED_SPEED 7.0f // PC flt_9E2A04: m/s
#define DRIFTSCORING_WARNING_1 60.0f // PC flt_9C7D08: meters behind
#define DRIFTSCORING_WARNING_2 90.0f // PC flt_9E2A0C
#define DRIFTSCORING_TOO_SLOW 125.0f // PC flt_9E2A10: the event ends
#define LANGHASH_DRIFT_WARNING_1 0x06E851EB // First warning (InGame language file)
#define LANGHASH_DRIFT_WARNING_2 0xC81B75D5 // Second warning
#define DRIFTSCORINGSTATUS_TOO_SLOW 2 // mStatus (DALRacer::GetDriftWasTooSlow)
inline void(__thiscall* DriftScoring_Finalize)(void* Scoring) = (void(__thiscall*)(void*))ADDR(0x6591A0); // (0x6BE1F0)
#define DRIFTSCORING_NEW_RUN_PERCENT 10.0f // Progress this far behind mPercentRaceComplete is a new run (restart, next race)

void InstallDriftScoring();

// DriftScoring::Reset (0x6588E0) adds the player to the drift leaderboard with the user profile's name ("Player" on GVR): call 0x658A28 to
// DriftScoring::AddRacer (0x658180, thiscall: index, name, type 0 = human 1 = other player 2 = AI). [HUD] PlayerName gives it the racer name.
#define DRIFTSCORING_RESET_ADDPLAYER_CALL ADDR(0x658A28)
#define DRIFTSCORING_ADDRACER ADDR(0x658180)
void __fastcall DriftScoring_AddPlayer_Hook(void* DriftScoring, void*, int Index, const char* ProfileName, int Type);

// GVR's DriftScoring ctor (0x6592F0) clears its AI opponents flag (+8), which PC's (0x6BE340) sets: no AI drift scores, the leaderboard lists only the player.
// mov [esi+8], bl; mov [esi+9], bl -> mov word ptr [esi+8], 1 (+9 stays 0)
#define DRIFTSCORING_CTOR_AIOPPONENTS ADDR(0x659334)

#define DRIFTSCORING_RESET ADDR(0x6588E0) // thiscall

// DriftScoring+0x98: map<int racer id, vector<int>> of each AI drifter's cumulative score at every section of every lap (last = total), operator[] 0x6559D0.
// AI racer ids 2-4, 2 has the highest total (Game_PrecalculateDriftOpponentScores).
#define DRIFTSCORING_AISCORES 0x98
#define DRIFTSCORING_AISCORES_GET ADDR(0x6559D0) // thiscall (map, int* RacerId), vector<int>*
