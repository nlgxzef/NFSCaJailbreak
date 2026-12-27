#pragma once

#include "InGameFunctions.h"
#include "Attrib.h"
#include "Defines.h"

// PS3 symbols, same layout on PC and Arcade
struct GRaceIndexData
{
	Hash mKey;
	char mEventID[10];
	WORD mChallengeGoal;
	unsigned int mChallengeType;
	unsigned int mRaceHash;
	unsigned int mFlags;
	float mLength;
	short mLocalizationTag;
	WORD mCash;
	WORD mReputation;
	WORD mRivalBest;
	BYTE mNumLaps;
	BYTE mRegion;
	char mCopDensity;
	char mRaceType;
	BYTE mMapX1;
	BYTE mMapY1;
	BYTE mMapX2;
	BYTE mMapY2;
	unsigned int mPlayerCarTypeHash;
	float mTrackRecord;
	float mTrackPosX;
	float mTrackPosY;
};

#define GRACEINDEX_FLAG_LOOPING 0x100 // mFlags

struct GRaceParameters
{
	void* vtable;
	GRaceIndexData* mIndex; // Set for races copied to a GRaceCustom, NULL for races from the database
	AttribInstance* mRaceRecord; // Attrib::Gen::gameplay*
	void* mParentVault; // GVault*
	void* mChildVault; // GVault*
};

static_assert(sizeof(GRaceIndexData) == 0x40);
static_assert(offsetof(GRaceIndexData, mFlags) == 0x18);
static_assert(offsetof(GRaceIndexData, mNumLaps) == 40);
static_assert(sizeof(GRaceParameters) == 0x14);

inline bool(__thiscall* GRaceParameters_GetNoPostRaceScreen)(GRaceParameters* RaceParameters) = (bool(__thiscall*)(GRaceParameters*))ADDR(0x5F5D70);
inline int(__thiscall* GRaceParameters_GetRaceType)(GRaceParameters* RaceParameters) = (int(__thiscall*)(GRaceParameters*))ADDR(0x5D23A0);
inline bool(__thiscall* GRaceParameters_HasRoute)(GRaceParameters* RaceParameters) = (bool(__thiscall*)(GRaceParameters*))ADDR(0x5F42A0); // PC: sub_63CB50
inline int(__thiscall* GRaceParameters_GetNumCheckpoints)(void* Instance) = (int(__thiscall*)(void*))ADDR(0x5CECB0); // Length of the Checkpoint attribute (PC: sub_60E5F0)
inline void(__thiscall* GRaceParameters_GetStartPosition)(GRaceParameters* RaceParameters, float* Position) = (void(__thiscall*)(GRaceParameters*, float*))ADDR(0x5F3F80);
inline void(__thiscall* GRaceParameters_GetStartDirection)(GRaceParameters* RaceParameters, float* Direction) = (void(__thiscall*)(GRaceParameters*, float*))ADDR(0x5F4100);
inline void(__thiscall* GRaceParameters_GetFinishPosition)(GRaceParameters* RaceParameters, float* Position) = (void(__thiscall*)(GRaceParameters*, float*))ADDR(0x5F42F0);
inline void(__thiscall* GRaceParameters_GetFinishDirection)(GRaceParameters* RaceParameters, float* Direction) = (void(__thiscall*)(GRaceParameters*, float*))ADDR(0x5F4410);
inline int(__thiscall* GRaceParameters_GetNumOpponents)(GRaceParameters* RaceParameters) = (int(__thiscall*)(GRaceParameters*))ADDR(0x5F3F50);
inline bool(__thiscall* GRaceParameters_GetIsChallengeSeriesRace)(GRaceParameters* RaceParameters) = (bool(__thiscall*)(GRaceParameters*))ADDR(0x5F5B50);
inline bool(__thiscall* GRaceParameters_GetIsRollingStart)(GRaceParameters* RaceParameters) = (bool(__thiscall*)(GRaceParameters*))ADDR(0x5F5EB0);
inline bool(__thiscall* GRaceParameters_GetIsBossRace)(GRaceParameters* RaceParameters) = (bool(__thiscall*)(GRaceParameters*))ADDR(0x5F5850);
inline bool(__thiscall* GRaceParameters_GetIsTutorialRace)(GRaceParameters* RaceParameters) = (bool(__thiscall*)(GRaceParameters*))ADDR(0x5F58B0);
inline int(__thiscall* GRaceParameters_GetLocalizationTag)(GRaceParameters* RaceParameters) = (int(__thiscall*)(GRaceParameters*))ADDR(0x5D2340); // TRACK_NAME_%03d_LC
inline bool(__thiscall* GRaceParameters_GetIsCanyonSprintRace)(GRaceParameters* RaceParameters) = (bool(__thiscall*)(GRaceParameters*))ADDR(0x5F4DF0);
inline bool(__thiscall* GRaceParameters_GetIsDDayRace)(GRaceParameters* RaceParameters) = (bool(__thiscall*)(GRaceParameters*))ADDR(0x5F57F0);
inline bool(__thiscall* GRaceParameters_GetIsPursuitRace)(GRaceParameters* RaceParameters) = (bool(__thiscall*)(GRaceParameters*))ADDR(0x5F5970);

int GRaceParameters_GetNumLaps(GRaceParameters* RaceParameters);
bool GRaceParameters_GetIsLoopingRace(GRaceParameters* RaceParameters);
void GRaceParameters_GenerateIndex_NumLapsCodeCave();
void GRaceParameters_GenerateIndex_IsLoopingRaceCodeCave();

inline const char*(__thiscall* GRaceParameters_GetEventID)(void* RaceParameters) = (const char*(__thiscall*)(void*))ADDR(0x5D2370); // (0x613590)

void __fastcall GRaceParameters_SetupTimeOfDay_Hook(void* RaceParameters, void*);

// [ArcadeCareer] EventOpponents: GRaceParameters::GetOpponentChar(index) reads the race's opponents array (0x5839FA1A) at the racer's index;
// past its end it finds no character and Game_InitRacers crashes. More opponents than the array has start over from its first one.
#define GRACEPARAMETERS_OPPONENTS_KEY 0x5839FA1A
#define GRACEPARAMETERS_MAX_OPPONENTS 32
inline void*(__thiscall* GRaceParameters_GetOpponentChar)(GRaceParameters* RaceParameters, unsigned int Index) = (void*(__thiscall*)(GRaceParameters*, unsigned int))ADDR(0x5F67E0); // GCharacter*
inline const GameAddress GRaceParameters_GetOpponentChar_Calls[] = { 0x61A033, 0x61A181, 0x61A277 }; // Game_InitRacers
void* __fastcall GRaceParameters_GetOpponentChar_Hook(GRaceParameters* RaceParameters, void*, unsigned int Index);
