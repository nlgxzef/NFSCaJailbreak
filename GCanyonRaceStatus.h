#pragma once

#include "Defines.h"
#include "ISimable.h"

// PS3 symbols, same layout on PC and Arcade
struct GCanyonRacer
{
	float mScore;
	int mRacerIndex;
	struct ISimable* mSimable;
	int mRacerType; // ECanyonRacer
	float mPercentComplete;
	BYTE Unknown14[0x40]; // mPercentCompleteCap to mRaceTime
};

struct GCanyonRaceStatus
{
	bool mIsValid;
	bool mIsOnline;
	bool mIsFirstStage;
	bool mFinalizedScore;
	BYTE Unknown04[0x2C]; // mCollisionRacer to mRaceState
	GCanyonRacer mRacers[2];
	BYTE UnknownD8[0x3C]; // mMeanTugRatio to mCanyonDropZoneHandler
};

inline void(__thiscall* GCanyonRaceStatus_FinalizeScores)(GCanyonRaceStatus* CanyonStatus) = (void(__thiscall*)(GCanyonRaceStatus*))ADDR(0x5E4980); // PC: 0x62BAB0
static_assert(sizeof(GCanyonRaceStatus) == 0x114);
static_assert(sizeof(GCanyonRacer) == 0x54);
