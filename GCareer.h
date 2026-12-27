#pragma once

#include "InGameFunctions.h"
#include "Attrib.h"
#include "GRacerInfo.h"
#include "Defines.h"
#include "GRaceParameters.h"
#include "GlobalVariables.h"
#include "ISimable.h"

// eastl::map (PS3: GCareerElementSet<T>, NODE_DISTANCE_MAP)
struct EastlMap
{
	DWORD mCompare; // eastl::less
	void* mAnchor[3]; // mpNodeRight, mpNodeLeft, mpNodeParent (root)
	char mColor;
	unsigned int mnSize;
	DWORD mAllocator;
};

// PS3 symbols, PC and Arcade layout (PS3 - 8: IVehicleCache is 8 bytes smaller)
struct GCareerElement
{
	void* vtable;
	AttribInstance mGameplay; // Attrib::Gen::gameplay base
	void* mOwner; // GCrew*
	void* mPreviousOwner; // GCrew*
	BYTE mFlags;
};

static_assert(sizeof(EastlMap) == 0x1C);
static_assert(sizeof(GCareerElement) == 0x20);

struct PresetCar;

inline DWORD**(__thiscall* GCareer_IsCrewMemberForPlayer)(EastlMap* CrewMap, DWORD** Result, Hash* Key) = (DWORD**(__thiscall*)(EastlMap*, DWORD**, Hash*))ADDR(0x5DC650); // Map find on GCareer::mCrewMembers, node + 20 = GCrewMember*

// GCareer::IsPlayerCrewWinner (PC 0x646A70): the winner's crew is GRaceStatus's crew list entry at the winner's mCrewIndex.
// In GVR's career races, the player's crew members get the slot of the rival crew they're listed with (Game_InitRacers, GRaceStatus::AddCrewRacer), so their wins count for that crew.
#define GCAREER_ISPLAYERCREWWINNER_CALL_GETDIDPLAYERSCREWWIN ADDR(0x49BAA7) // DALPlayer::GetDidPlayersCrewWin
#define GCAREER_ISPLAYERCREWWINNER_CALL_GETPLAYERWON ADDR(0x5FDBA3) // GRaceStatus::GetPlayerWon (career context)
#define GCAREER_ISPLAYERCREWWINNER_CALL_GETDYNAOUTROMOVIE ADDR(0x6058E3) // Game_GetDynaOutroMovie (PC 0x651A2F)
#define GCAREER_ISPLAYERCREWWINNER_CALL_GETDYNAOUTRONIS ADDR(0x60598A) // Game_GetDynaOutroNIS

struct GCrewMember;
struct GCareer
{
	BYTE Bases[0x18]; // IVehicleCache, UTL::COM::Object
	EastlMap mAreas;
	EastlMap mZones;
	EastlMap mTracks;
	EastlMap mPremises;
	EastlMap mCrewMembers; // Key -> GCrewMember*
	EastlMap mCrews;
	EastlMap mAvailableDriversPool;
	void* mPlayerCrew; // GCrew*
	int mCarClass; // GRace::RaceCarClass
	int mCurrentEventContext; // GCareer::EventContext, 1 = prologue
	void* mCachedTrack; // GCareerTrack*
	GCrewMember* mPlayerWingman;
};
static_assert(offsetof(GCareer, mCrewMembers) == 136);
static_assert(offsetof(GCareer, mCurrentEventContext) == 228);
inline GCareer* GetCareer() { return *(GCareer**)_GCareer; }
inline struct ISimable*(__thiscall* GCareer_GetCareerVehicle)(GCareer* Career) = (struct ISimable*(__thiscall*)(GCareer*))ADDR(0x5E15C0); // PC: 0x627BD0
inline bool(__thiscall* GCareer_IsPlayerCrewWinner)(GCareer* Career, void** WinningCrew) = (bool(__thiscall*)(GCareer*, void**))ADDR(0x5FD0C0);

bool __fastcall GCareer_IsPlayerCrewWinner_Hook(GCareer* Career, void*, void** WinningCrew);

inline void*(__thiscall* GCareer_GetTrackByRaceParameter)(struct GCareer* Career, GRaceParameters* Race) = (void*(__thiscall*)(struct GCareer*, GRaceParameters*))ADDR(0x5E8730); // GCareerTrack*

// Where PC refreshes the triggers
inline void(__thiscall* GCareer_UpdateTrackAvailability)(struct GCareer* Career) = (void(__thiscall*)(struct GCareer*))ADDR(0x5FCEE0); // (PC 0x6468A0)
#define GCAREER_UPDATETRACKAVAILABILITY_JMP_1 ADDR(0x5FF330) // (PC 0x648DF0, tail jmp)
#define GCAREER_UPDATETRACKAVAILABILITY_CALL_2 ADDR(0x5FF36D) // (PC 0x648E20)
#define GCAREER_UPDATETRACKAVAILABILITY_CALL_3 ADDR(0x5FFC8B) // (PC 0x6495E0)

void __fastcall GCareer_UpdateTrackAvailability_Hook(struct GCareer* Career, void*);

GCareerElement* GCareer_FindPremises(GCareer* Career, Hash TriggerKey);
