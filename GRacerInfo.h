#pragma once

#include "InGameFunctions.h"
#include "Defines.h"
#include "GTimer.h"

struct GCrewMember;

// PS3 symbols, Arcade layout (PC: 0x384 bytes, same as PS3)
struct GRacerInfo
{
	void* mhSimable; // HSIMABLE
	void* mGameCharacter; // GCharacter*
	int GVRUnknown08; // GVR (-1 after ClearAll)
	char mName[32];
	int mIndex;
	int mCrewIndex;
	int mCrewMemberRole; // eWingmanRole
	int mRanking;
	int mAiRanking;
	int GVRUnknown40; // GVR
	float mPctRaceComplete;
	bool mUseLowResModel;
	bool mKnockedOut;
	bool mTotalled;
	bool mEngineBlown;
	bool mBusted;
	bool mChallengeComplete;
	bool mFinishedRacing;
	bool mCameraDetached;
	bool GVRCrossedStartingLine; // GVR: set by GvrCheckpoint banners
	float mPctLapComplete;
	int mLapsCompleted;
	int mCheckpointsHitThisLap;
	int mTollboothsCrossed;
	float mTimeRemainingToBooth[16];
	int mSpeedTrapsCrossed;
	float mSpeedTrapSpeed[16];
	int mSpeedTrapPosition[16];
	float mDistToNextCheckpoint;
	float mDistanceDriven;
	float mTopSpeed;
	float mFinishingSpeed;
	float mPoundsNOSUsed;
	float mTimeCrossedLastCheck;
	float mTotalUpdateTime;
	int mNumPerfectShifts;
	int mNumTrafficCarsHit;
	float mSpeedBreakerTime;
	float mPointTotal;
	float mZeroToSixtyTime;
	float mQuarterMileTime;
	float mSplitTimes[4]; // At 20, 40, 60 and 80% of the race
	int mSplitRankings[4];
	BYTE Unknown17C[0x14]; // PS3: mDeltaXP to mPercScoreAsCop, GVR added 4 bytes
	GTimer mRaceTimer;
	GTimer mLapTimer;
	GTimer mCheckTimer;
	float mPursuitContribution;
	float mSavedPosition[3];
	float mSavedHeatLevel;
	float mSavedDirection[3];
	float mSavedSpeed;
	bool mDNF;
	bool mDidDisconnect;
	bool mIsControllingAI;
	float mTimeFacingWrongWay;
	GCrewMember* mCrewMember;
	BYTE Unknown1E4[4532 - 0x1E4]; // PS3: mPercentTimes to mLongestAirTime, GVR made it much bigger
};

// GVR's DNF (0x5FB440, the race timer ran out before the racer finished) sets the race time to 999.9 plus the part of the race left
#define GVR_DNF_RACE_TIME 999.0f
inline bool GRacerInfo_IsGVRDNF(GRacerInfo* Racer) { return Racer && Racer->mRaceTimer.mTotalTime >= GVR_DNF_RACE_TIME; }

static_assert(offsetof(GRacerInfo, mName) == 12);
static_assert(offsetof(GRacerInfo, mIndex) == 44);
static_assert(offsetof(GRacerInfo, mCrewIndex) == 48);
static_assert(offsetof(GRacerInfo, mRanking) == 56);
static_assert(offsetof(GRacerInfo, mPctRaceComplete) == 68);
static_assert(offsetof(GRacerInfo, mFinishedRacing) == 78);
static_assert(offsetof(GRacerInfo, GVRCrossedStartingLine) == 80);
static_assert(offsetof(GRacerInfo, mPctLapComplete) == 84);
static_assert(offsetof(GRacerInfo, mLapsCompleted) == 88);
static_assert(offsetof(GRacerInfo, mCheckpointsHitThisLap) == 92);
static_assert(offsetof(GRacerInfo, mDistToNextCheckpoint) == 296);
static_assert(offsetof(GRacerInfo, mFinishingSpeed) == 308);
static_assert(offsetof(GRacerInfo, mPointTotal) == 336);
static_assert(offsetof(GRacerInfo, mSplitTimes) == 348);
static_assert(offsetof(GRacerInfo, mSplitRankings) == 364);
static_assert(offsetof(GRacerInfo, mRaceTimer) == 400);
static_assert(offsetof(GRacerInfo, mCheckTimer) == 424);
static_assert(offsetof(GRacerInfo, mSavedPosition) == 440);
static_assert(offsetof(GRacerInfo, mSavedSpeed) == 468);
static_assert(offsetof(GRacerInfo, mDNF) == 472);
static_assert(offsetof(GRacerInfo, mCrewMember) == 480);
static_assert(sizeof(GRacerInfo) == 4532);

inline void(__thiscall* GRacerInfo_StartRace)(GRacerInfo* RacerInfo) = (void(__thiscall*)(GRacerInfo*))ADDR(0x5FF510);
inline void(__thiscall* GRacerInfo_StartCheckpoint)(GRacerInfo* RacerInfo, int Checkpoint) = (void(__thiscall*)(GRacerInfo*, int))ADDR(0x5FB370);
inline double(__thiscall* GRacerInfo_GetRaceTime)(GRacerInfo* RacerInfo) = (double(__thiscall*)(GRacerInfo*))ADDR(0x5D6020); // PC: GTimer::GetTime(RacerInfo + 408)
inline void(__thiscall* GRacerInfo_ClearAll)(GRacerInfo* RacerInfo) = (void(__thiscall*)(GRacerInfo*))ADDR(0x5DD0A0); // PC: GRacerInfo::SetIndex
inline void(__thiscall* GRacerInfo_SetName)(GRacerInfo* RacerInfo, const char* Name) = (void(__thiscall*)(GRacerInfo*, const char*))ADDR(0x5D1400); // PC: sub_612E40
inline void(__thiscall* GRacerInfo_SetCrewMemberInfo)(GRacerInfo* RacerInfo, GCrewMember* CrewMember, int Team) = (void(__thiscall*)(GRacerInfo*, GCrewMember*, int))ADDR(0x5D1530);

inline bool(__thiscall* GRacerInfo_GetIsHuman)(GRacerInfo* RacerInfo) = (bool(__thiscall*)(GRacerInfo*))ADDR(0x5DF940); // PC: 0x625A50
inline void(__thiscall* GRacerInfo_FinishRace)(GRacerInfo* RacerInfo) = (void(__thiscall*)(GRacerInfo*))ADDR(0x5FB440); // PC: 0x6449D0
inline void(__thiscall* GRacerInfo_AddToPointTotal)(GRacerInfo* RacerInfo, float Points) = (void(__thiscall*)(GRacerInfo*, float))ADDR(0x5D1420);
void GRacerInfo_FinalizeRaceStats(GRacerInfo* RacerInfo);
bool GRacerInfo_GetIsWingman(GRacerInfo* RacerInfo);

inline injector::hook_back<decltype(GRacerInfo_StartRace)> hb_GRacerInfo_StartRace;
void __fastcall GRacerInfo_StartRace_Hook(GRacerInfo* RacerInfo, void*);
extern GRacerInfo* PctRacerInfo;
extern int PctCheckpoint;
float WrapRaceDistance(float Distance, float LapLength);
float __fastcall GRacerInfo_GetDistToNextCheckpoint_Hook(GRacerInfo* RacerInfo, void*, float Distance, int*);

#define GRACERINFO_SIZE 4532               // PC: 900
