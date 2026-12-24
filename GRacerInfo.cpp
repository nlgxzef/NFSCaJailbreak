#include "stdafx.h"
#include "GRacerInfo.h"
#include "GRaceParameters.h"
#include "GRaceStatus.h"
#include "Interfaces.h"
#include "DebugLog.h"
#include "IWingman.h"

// 0x60E62E (Game_StartRaceTimers, call GRacerInfo::StartRace)
// GVR code expects a GvrCheckpoint banner to mark the racer as past the starting line. There are no banners without -race,
// so mark the racer as started when the race starts like PC does.
void __fastcall GRacerInfo_StartRace_Hook(GRacerInfo* RacerInfo, void*)
{
	hb_GRacerInfo_StartRace.fun(RacerInfo);
	RacerInfo->GVRCrossedStartingLine = true;
}

// Checkpoint segment the racer is in, found from its route distance (PC GRacerInfo::Update local). Used by the percent complete hook.
GRacerInfo* PctRacerInfo = nullptr;

int PctCheckpoint = 0;

// Wraps the route distance to the lap (PC: sub_46DBC0)
float WrapRaceDistance(float Distance, float LapLength)
{
	LapLength = fabsf(LapLength);
	if (LapLength <= 0.0f) return Distance;
	float Laps = Distance / LapLength;
	float WholeLaps = (float)(int)Laps;
	if (WholeLaps > Laps) WholeLaps -= 1.0f;
	return LapLength * (Laps - WholeLaps);
}

// 0x5FB06E (GRacerInfo::Update, distance to the next checkpoint)
// Port of PC GRacerInfo::GetDistToNextCheckpoint (sub_644030). GVR counts from the last triggered checkpoint instead.
float __fastcall GRacerInfo_GetDistToNextCheckpoint_Hook(GRacerInfo* RacerInfo, void*, float Distance, int*)
{
	GRaceStatus* RaceStatus = GetRaceStatus();
	int NumSegments = RaceStatus->mNumRaceSegments;
	float* SegmentLengths = RaceStatus->mSegmentLengths;

	PctRacerInfo = RacerInfo;
	PctCheckpoint = RacerInfo->mCheckpointsHitThisLap;

	if (GRaceParameters_GetIsLoopingRace(RaceStatus->mRaceParms))
	{
		float LapLength = RaceStatus->fSubsequentLapLength;
		float FirstLapLength = RaceStatus->fFirstLapLength;
		Distance = WrapRaceDistance(Distance, LapLength);

		bool IsFirstLap = RacerInfo->mLapsCompleted == 0;
		if (IsFirstLap)
		{
			if (!RacerInfo->mCheckpointsHitThisLap && Distance > SegmentLengths[NumSegments - 1])
				Distance -= LapLength;
			Distance = Distance + FirstLapLength - LapLength;
		}

		for (int i = 0; i < NumSegments - 1; i++)
		{
			int Segment = IsFirstLap && i == 0 ? NumSegments - 1 : i;
			float Remaining = SegmentLengths[Segment] - Distance;
			if (Remaining >= 0.0f)
			{
				PctCheckpoint = i;
				return Remaining;
			}
			Distance = -Remaining;
		}
		return 0.0f;
	}

	for (int i = 0; i < NumSegments; i++)
	{
		float Remaining = SegmentLengths[i] - Distance;
		if (Remaining >= 0.0f)
		{
			PctCheckpoint = i;
			return Remaining;
		}
		Distance = -Remaining;
	}
	return 0.0f;
}

// PC 0x625A90: the racer follows a leader
bool GRacerInfo_GetIsWingman(GRacerInfo* RacerInfo)
{
	ISimable* Simable = RacerInfo->mhSimable ? FindSimable(RacerInfo->mhSimable) : nullptr;
	IWingman* Wingman = Simable ? (IWingman*)Simable->Find(IWingman_IHandle) : nullptr;
	return Wingman && Wingman->GetLeader();
}

#define SPEEDTRAP_POINTS_LOST_PER_SECOND 0x26FD42B0 // int, race record

// Port of PC 0x644BC0 (GRacerInfo::FinalizeRaceStats): the race is over, so a racer who is still driving gets an estimated time from the part of the race they drove and counts as finished
void GRacerInfo_FinalizeRaceStats(GRacerInfo* RacerInfo)
{
	if (RacerInfo->mFinishedRacing) return;

	GRaceStatus* RaceStatus = GetRaceStatus();
	GRaceParameters* Race = RaceStatus->mRaceParms;
	int RaceType = GRaceParameters_GetRaceType(Race);
	bool IsHuman = GRacerInfo_GetIsHuman(RacerInfo);
	float Time = (float)GTimer_GetTime(&RacerInfo->mRaceTimer);
	float EstimatedTime = Time;
	float PctComplete = RacerInfo->mPctRaceComplete;

	if (RaceType == GRACE_TYPE_CANYON)
	{
		PctComplete = 0.0f;
		for (GCanyonRacer& Racer : RaceStatus->mCanyonStatus.mRacers)
			if (Racer.mSimable && Racer.mSimable->mHandle == RacerInfo->mhSimable) PctComplete = Racer.mPercentComplete;
		GCanyonRaceStatus_FinalizeScores(&RaceStatus->mCanyonStatus);
	}
	else if (PctComplete > 0.1f) EstimatedTime = Time / (PctComplete * 0.01f);
	else if (RaceType == GRACE_TYPE_ENCOUNTER) EstimatedTime = Time * 1000.0f;

	if (RaceType == GRACE_TYPE_DRAG && (RacerInfo->mTotalled || RacerInfo->mEngineBlown || PctComplete < 0.4f))
	{
		EstimatedTime = 0.0f;
		RacerInfo->mDNF = true;
	}

	if (!IsHuman)
	{
		// The time the racer would have needed to the finish costs points
		if (RaceType == GRACE_TYPE_SPEEDTRAP && EstimatedTime > Time)
			GRacerInfo_AddToPointTotal(RacerInfo, (Time - EstimatedTime) * Race->mRaceRecord->Get<int>(SPEEDTRAP_POINTS_LOST_PER_SECOND, 0));

		if (GRaceParameters_GetIsLoopingRace(Race))
		{
			int NumLaps = min(GRaceParameters_GetNumLaps(Race), GRACESTATUS_MAX_LAPS);
			int Lap = RacerInfo->mLapsCompleted;
			float LapTimes = 0.0f;
			for (int i = 0; i < NumLaps; i++)
			{
				float LapTime = RaceStatus->mLapTimes[i][RacerInfo->mIndex];
				if (LapTime == 0.0f)
				{
					Lap = i;
					break;
				}
				LapTimes += LapTime;
			}
			if (Lap >= 0 && Lap < GRACESTATUS_MAX_LAPS) RaceStatus->mLapTimes[Lap][RacerInfo->mIndex] = EstimatedTime - LapTimes;
		}

		const float Splits[4] = { 0.2f, 0.4f, 0.6f, 0.8f };
		float PctDriven = RacerInfo->mDNF ? PctComplete : 1.0f;
		for (int i = 0; i < 4; i++)
		{
			if (RacerInfo->mSplitTimes[i] == 0.0f && PctDriven >= Splits[i]) RacerInfo->mSplitTimes[i] = EstimatedTime * Splits[i];
			if (!RacerInfo->mSplitRankings[i]) RacerInfo->mSplitRankings[i] = RacerInfo->mRanking;
		}
	}

	if (!RacerInfo->mDNF)
	{
		if (RaceType != GRACE_TYPE_KNOCKOUT && RaceType != GRACE_TYPE_PURSUIT_TAG)
		{
			RacerInfo->mRaceTimer.mRunning = false;
			RacerInfo->mRaceTimer.mTotalTime = EstimatedTime;
		}
		GRacerInfo_FinishRace(RacerInfo);
	}
	DebugLog("FinalizeRaceStats: %s, position %d, %.1f%%, time %.2f -> %.2f, points %.1f%s", RacerInfo->mName, RacerInfo->mRanking, PctComplete, Time, EstimatedTime, RacerInfo->mPointTotal, RacerInfo->mDNF ? ", DNF" : "");
}
