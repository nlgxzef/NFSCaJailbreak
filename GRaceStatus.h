#pragma once

#include "InGameFunctions.h"
#include "GRacerInfo.h"
#include "GRaceParameters.h"
#include "GTrigger.h"
#include "GCareer.h"
#include "Defines.h"
#include "GCanyonRaceStatus.h"
#include "GCrewMember.h"
#include "GRuntimeInstance.h"
#include "GTimer.h"
#include "GlobalVariables.h"

#define GRACESTATUS_PLAYMODE_RACING 1 // mPlayMode, 0 = roaming
#define GRACESTATUS_MAX_LAPS 10

// PS3 symbols, Arcade layout. GVR moved the route metrics and added its own after the racers (PC: PS3 - 8, racers 900 bytes).
struct GRaceStatus
{
	BYTE Bases[0x18]; // IVehicleCache, UTL::COM::Object
	GRacerInfo mRacerInfo[30];
	GRacerInfo* mLazyRankingInfo[30];
	int mRacerCount;
	int mNumCrews;
	bool mIsLoading;
	int mPlayMode;
	int mRaceContext; // GRace::Context, 3 = career
	GRaceParameters* mRaceParms;
	void* mRaceBin; // GRaceBin*
	GTimer mRaceMasterTimer;
	BYTE Unknown136144[136212 - 136144];
	float mLapTimes[GRACESTATUS_MAX_LAPS][30]; // Lap, racer
	BYTE Unknown137412[157176 - 137412];
	float mSegmentLengths[18];
	int mNumRaceSegments; // Checkpoint segment count
	float GVRLopsidedSegmentLengths[18]; // GVR
	int GVRNumLopsidedSegments; // GVR
	int GVRNumRaceSegmentsOverride; // GVR: used instead of the race's checkpoint count when not 0
	float fRaceLength;
	float fSubsequentLapLength;
	float fFirstLapLength; // GVR uses it for the final lap length
	EastlMap mRaceDistanceMap; // NODE_DISTANCE_MAP: route node -> race distance
	BYTE mRevealedShortcuts[32];
	short mSideRoutes[32]; // Shortcut (side route) segment fIndex, -1 = none (GRaceStatus::GetSideRouteShortcutNumber)
	BYTE mSlowcuts[32];
	int mShortcutPairs[32];
	BYTE mShortcutsExitSegmentReachedByActivatedPathy[32];
	BYTE mShortcutsExittedByActivatedPathy[32]; // The scout wingman left this shortcut
	int mIndexOfLastShortcutInRace;
	bool mCaluclatedAdaptiveGain; // PS3's spelling. Cleared by SetRacing
	float fCatchUpIntegral;
	float fCatchUpDerivative; // GVR removed fCatchUpAdaptiveBonus after it
	BYTE Unknown157708[157812 - 157708];
	int nSpeedTraps;
	GRuntimeInstance* aSpeedTraps[16];
	bool mVehicleCacheLocked;
	unsigned int mRaceRouteFlags;
	BYTE Unknown157888[12];
	void* mCrews[4]; // GCrew*
	GCanyonRaceStatus mCanyonStatus;
};

static_assert(offsetof(GRaceStatus, mRacerInfo) == 24);
static_assert(offsetof(GRaceStatus, mRacerCount) == 136104);
static_assert(offsetof(GRaceStatus, mRaceContext) == 136120);
static_assert(offsetof(GRaceStatus, mRaceParms) == 136124);
static_assert(offsetof(GRaceStatus, mRaceMasterTimer) == 136132);
static_assert(offsetof(GRaceStatus, mLapTimes) == 136212);
static_assert(offsetof(GRaceStatus, mNumRaceSegments) == 157248);
static_assert(offsetof(GRaceStatus, GVRLopsidedSegmentLengths) == 157252);
static_assert(offsetof(GRaceStatus, GVRNumLopsidedSegments) == 157324);
static_assert(offsetof(GRaceStatus, fRaceLength) == 157332);
static_assert(offsetof(GRaceStatus, fFirstLapLength) == 157340);
static_assert(offsetof(GRaceStatus, mRaceDistanceMap) == 157344);
static_assert(offsetof(GRaceStatus, mRevealedShortcuts) == 157372); // GRaceStatus_ResetShortcuts
static_assert(offsetof(GRaceStatus, mSideRoutes) == 157404);
static_assert(offsetof(GRaceStatus, mShortcutsExittedByActivatedPathy) == 157660);
static_assert(offsetof(GRaceStatus, mCaluclatedAdaptiveGain) == 157696);
static_assert(offsetof(GRaceStatus, fCatchUpIntegral) == 157700);
static_assert(offsetof(GRaceStatus, nSpeedTraps) == 157812);
static_assert(offsetof(GRaceStatus, mRaceRouteFlags) == 157884);
static_assert(offsetof(GRaceStatus, mCrews) == 157900);
static_assert(offsetof(GRaceStatus, mCanyonStatus) == 157916);

inline GRaceStatus* GetRaceStatus() { return *(GRaceStatus**)_GRaceStatus; }
inline int(__thiscall* GRaceStatus_GetRacerIndex)(GRaceStatus* RaceStatus, void* Simable) = (int(__thiscall*)(GRaceStatus*, void*))ADDR(0x5DED30); // ISimable* -> mRacerInfo index, -1 if not racing
// GRaceStatus::GetPlayerWon (PC 0x647540): the winner is the player or the player's wingman (career context: GCareer::IsPlayerCrewWinner)
inline double(__thiscall* GRaceStatus_GetRaceTime)(GRaceStatus* RaceStatus) = (double(__thiscall*)(GRaceStatus*))ADDR(0x5D6CC0); // Race time elapsed (GVR's timer: GvrRaceTime_Limit minus this)
inline GRacerInfo*(__thiscall* GRaceStatus_GetMainBoss)(GRaceStatus* RaceStatus) = (GRacerInfo*(__thiscall*)(GRaceStatus*))ADDR(0x5FA660); // The racer whose crew member is a career boss (Kenji, Angie, Wolf, Darius); used by the boss NIS and music
inline bool(__thiscall* GRaceStatus_GetPlayerWon)(GRaceStatus* RaceStatus) = (bool(__thiscall*)(GRaceStatus*))ADDR(0x5FDB80);

// PS3 symbols, same layout on PC and Arcade
struct WRoadSegment
{
	WORD fNodeIndex[2];
	WORD nLength;
	short fRoadID;
	short fIndex;
	WORD fFlags;
	WORD fEndHandleLength;
	WORD fStartHandleLength;
	char vEndHandle[3];
	char vStartHandle[3];
};

static_assert(sizeof(WRoadSegment) == 22);

// PS3 symbols, same layout on PC and Arcade
struct WRoadNode
{
	float fPosition[3];
	short fIndex;
	short fProfileIndex;
	BYTE fNumSegments;
	WORD fSegmentIndex[7];
};
static_assert(sizeof(WRoadNode) == 32);

#define WROADSEGMENT_FLAG_DECISION 0x1 // Junction segment (PC 0x7EB6C0 skips these)
#define WROADSEGMENT_FLAG_SHORTCUT 0x800 // Side route
#define GRACESTATUS_NUM_SHORTCUTS 32
#define GRACESTATUS_NO_SHORTCUT 255
int GRaceStatus_GetSideRouteShortcutNumber(GRaceStatus* RaceStatus, short SideRoute); // PC 0x6125E0: index in mSideRoutes, 255 if none

struct ISimable;

inline void(__thiscall* GRaceStatus_ResetShortcuts)(GRaceStatus* RaceStatus) = (void(__thiscall*)(GRaceStatus*))ADDR(0x5D0AE0); // PC: sub_6123C0
inline void(__thiscall* GRaceStatus_RouteList_Clear)(void* List, void* Head) = (void(__thiscall*)(void*, void*))ADDR(0x5DCAF0); // PC: sub_6229A0
inline double(__thiscall* GRaceStatus_DetermineSegmentLength)(GRaceStatus* RaceStatus, float* Positions, float* Directions, int From, int To, float RaceDistance, int GvrFirstSegment, int GvrLastSegment) = (double(__thiscall*)(GRaceStatus*, float*, float*, int, int, float, int, int))ADDR(0x5F23D0); // PC: sub_641A80
inline void(__thiscall* GRaceStatus_ProcessRaceRoute)(GRaceStatus* RaceStatus) = (void(__thiscall*)(GRaceStatus*))ADDR(0x5F8C50); // PC: sub_6421D0
inline void(__thiscall* GRaceStatus_SetRacing)(GRaceStatus* RaceStatus) = (void(__thiscall*)(GRaceStatus*))ADDR(0x5FDDA0); // PC: GRaceStatus::SetRacing
inline void(__thiscall* GRaceStatus_MarkRaceRouteJunctions)(GRaceStatus* RaceStatus) = (void(__thiscall*)(GRaceStatus*))ADDR(0x5D6D90); // PC: sub_61B540
inline void(__thiscall* GRaceStatus_SetCheckpointTime)(GRaceStatus* RaceStatus, int Lap, int Checkpoint, int RacerIndex, float Time) = (void(__thiscall*)(GRaceStatus*, int, int, int, float))ADDR(0x5D0F70);
inline GRacerInfo*(__thiscall* GRaceStatus_AddSimablePlayer)(GRaceStatus* RaceStatus, ISimable* Simable) = (GRacerInfo*(__thiscall*)(GRaceStatus*, ISimable*))ADDR(0x5DEE60); // PC: sub_624F80
inline bool(__thiscall* GRaceStatus_SetNextCheckpointPos)(GRaceStatus* RaceStatus, GRuntimeInstance* RuntimeInstance) = (bool(__thiscall*)(GRaceStatus*, GRuntimeInstance*))ADDR(0x5F8A80);

inline injector::hook_back<decltype(ELoadingScreenOff_Constructor)> hb_SetRoaming_ELoadingScreenOff;
void* __fastcall SetRoaming_ELoadingScreenOff_Hook(void* Event, void*, int LoadingRequest);
extern float RaceRouteLapOffset;
void __stdcall RouteNode_SetRaceDistance_Args(float* Args, float SegmentLength);
void RouteNode_SetRaceDistanceCodeCave();
#define GVRROUTESEGMENTS_MAX 140 // GRaceStatus+0x263C4: GVR's copy of a segment's road segments (ints), count at +0x265F4, right before mSegmentLengths
void GRaceStatus_DetermineSegmentLength_RouteCountCodeCave();
inline injector::hook_back<double(__thiscall*)(GRaceStatus* RaceStatus, int Segment, int Lap)> hb_GRaceStatus_GetSegmentLength;
double __fastcall GRaceStatus_GetSegmentLength(GRaceStatus* RaceStatus, void*, int Segment, int Lap);
inline injector::hook_back<double(__thiscall*)(GRaceStatus* RaceStatus, int Lap)> hb_GRaceStatus_GetLapLength;
double __fastcall GRaceStatus_GetLapLength(GRaceStatus* RaceStatus, void*, int Lap);
double __fastcall GRaceStatus_GetRouteLapLength(GRaceStatus* RaceStatus, void*, int);
int GRaceStatus_GetRaceNumLaps(GRaceStatus* RaceStatus, GRaceParameters* RaceParameters);
inline injector::hook_back<void(__thiscall*)(GRaceStatus* RaceStatus)> hb_GRaceStatus_DetermineRaceLength;
void __fastcall GRaceStatus_DetermineRaceLength(GRaceStatus* RaceStatus, void*);
void __fastcall GRaceStatus_DetermineRaceLength_Hook(GRaceStatus* RaceStatus, void*);
double __fastcall GRaceStatus_UpdatePctRaceComplete_Hook(GRaceStatus* RaceStatus, void*, GRacerInfo* RacerInfo);
void GRaceStatus_AddWingmanRacer(void* WingmanVehicle, GCrewMember* CrewMember);

// GVR emptied GRaceStatus::FinalizeRaceStats and StopMasterTimer (both are eWaitUntilRenderingDone, 0x513820) but left the calls in place
#define GRACESTATUS_FINALIZERACESTATS_CALL_CALCULATERANKING ADDR(0x601D9B) // Game.CalculateRanking (Lua), before GRaceStatus::CalculateRankings
#define GRACESTATUS_FINALIZERACESTATS_CALL_CALCULATERANKING_CANYON ADDR(0x601E16)
#define GRACESTATUS_FINALIZERACESTATS_CALL_ENTERPOSTRACEFLOW ADDR(0x611206) // Game_EnterPostRaceFlow
#define LUA_GRACESTATUS_FINALIZERACESTATS_MOV ADDR(0x61B709) // LuaBindery::BindCustomMethods: mov eax, function
#define LUA_GRACESTATUS_STOPMASTERTIMER_MOV ADDR(0x61B6F1)
#define GRACESTATUS_STOPMASTERTIMER_CALL_ABANDONRACE ADDR(0x6090E0) // Game_AbandonRace
void __fastcall GRaceStatus_FinalizeRaceStats(GRaceStatus* RaceStatus);
void __fastcall GRaceStatus_StopMasterTimer(GRaceStatus* RaceStatus);
bool GRaceStatus_IsPlayersRaceOver();

// --- Adaptive difficulty ([Race] AdaptiveDifficulty) ---
// Career races: a -1 to 1 value in the save (DAL_CAREER_6000) goes up when the player wins and down when they lose, by how far apart they and the rivals were.
// It scales the rivals' skill and the career catch-up. GVR emptied UpdateAdaptiveDifficulty and SyncronizeAdaptiveBonus, but left the calls and the save's value.
enum eAdaptiveGainReason // PS3 symbols
{
	kAdaptiveGain_FromEngineBlown,
	kAdaptiveGain_FromVehicleDestroyed,
	kAdaptiveGain_FromFinalizeRace,
	kAdaptiveGain_FromRacerKOed,
	kAdaptiveGain_FromRacerFinished,
	kAdaptiveGain_FromRestart,
};
#define GRACE_CONTEXT_CAREER 3
#define UPDATEADAPTIVEDIFFICULTY_CALL_KNOCKOUTRACER ADDR(0x60DF23) // Game_KnockoutRacer
#define UPDATEADAPTIVEDIFFICULTY_CALL_NOTIFYRACEFINISHED ADDR(0x612EC8) // Game_NotifyRaceFinished
#define UPDATEADAPTIVEDIFFICULTY_CALL_RESTARTRACE ADDR(0x62F50E) // ERestartRace::ERestartRace
#define UPDATEADAPTIVEDIFFICULTY_CALL_ENGINEBLOWN ADDR(0x6350E4) // EEngineBlown::~EEngineBlown
#define UPDATEADAPTIVEDIFFICULTY_CALL_VEHICLEDESTROYED ADDR(0x638372) // EVehicleDestroyed::~EVehicleDestroyed
#define SYNCRONIZEADAPTIVEBONUS_CALL_INITRACERS ADDR(0x619DCA) // Game_InitRacers
#define GETADAPTIVEBONUS_CALL_COMPUTESKILL ADDR(0x406580) // AIPerpVehicle::ComputeSkill: GVR's returns 0
// [Race] NoCatchUp: GRaceStatus::ComputeCatchUpSkill (0x5FA0C0, PC 0x643100) speeds AI racers up or down by their distance to the player,
// in races with catch up on and in every career race. False = no catch up, AIPerpVehicle::Update leaves the racer as it is.
#define GRACESTATUS_COMPUTECATCHUPSKILL_CALL ADDR(0x424453) // AIPerpVehicle::Update
#define GRACEPARAMETERS_GETCATCHUP_CALL_COMPUTESKILL ADDR(0x406458) // AIPerpVehicle::ComputeSkill: the catch up skill table (0x8A8A40) instead of 0x8A8A4C
inline bool(__thiscall* GRaceStatus_ComputeCatchUpSkill)(GRaceStatus* RaceStatus, GRacerInfo* RacerInfo, void* Pid, float* Output, float* Skill, bool OffWorld) = (bool(__thiscall*)(GRaceStatus*, GRacerInfo*, void*, float*, float*, bool))ADDR(0x5FA0C0);
bool __fastcall GRaceStatus_ComputeCatchUpSkill_Hook(GRaceStatus* RaceStatus, void*, GRacerInfo* RacerInfo, void* Pid, float* Output, float* Skill, bool OffWorld);
bool __fastcall GRaceParameters_GetCatchUp_NoCatchUp(void* RaceParameters);
#define CATCHUP_CAREER_SKILL_MOV ADDR(0x5FA0F4) // sub_5FA0C0 (PC 0x643100): mov [esp+38h], 0.5, the career catch-up. PC: (bonus + 1) / 2
void __fastcall GRaceStatus_UpdateAdaptiveDifficulty(GRaceStatus* RaceStatus, void*, eAdaptiveGainReason Reason, struct ISimable* Who);
void __fastcall GRaceStatus_SyncronizeAdaptiveBonus(GRaceStatus* RaceStatus);
float __fastcall GRaceStatus_GetAdaptiveBonus(GRaceStatus* RaceStatus);

// --- Crew races like PC ([Fixes] CrewRaceFix) ---
// GVR made GRaceStatus::IsCrewRace (PC 0x61BA70) a shared "return 0" stub (0x5A42A0), so the game never knew a race had the player's crew:
// DALEvent::GetEventIsCrewRace said no in career, the results screen judged a race the wingman won by the player's own position,
// and Game_StartRace skipped GCareer::ApplyCrewRaceModifiers (the crew's nitrous and draft zone perks). These calls get PC's IsCrewRace again.
#define ISCREWRACE_CALL_GETEVENTISCREWRACE ADDR(0x47B318) // DALEvent::GetEventIsCrewRace (career)
#define ISCREWRACE_CALL_STARTRACE_MODIFIERS ADDR(0x608C6A) // Game_StartRace: GCareer::ApplyCrewRaceModifiers
#define ISCREWRACE_CALL_STARTRACE_RACERS ADDR(0x608C86) // Game_StartRace: the crew manager's racer pass
bool __cdecl GRaceStatus_IsCrewRace();
void GRaceStatus_CrewRaceFix_Install();

inline injector::hook_back<decltype(GRaceStatus_SetRacing)> hb_GRaceStatus_SetRacing;
void __fastcall GRaceStatus_SetRacing_Hook(GRaceStatus* RaceStatus, void*);

inline GRacerInfo*(__cdecl* GRaceStatus_GetWinningPlayerInfo)() = (GRacerInfo*(__cdecl*)())ADDR(0x5F83D0); // PC: 0x641140

// 0x5F8EF0 (1 reference)
inline const GameAddress GRaceStatus_DetermineRaceLength_Calls[] =
{
	0x608DFB,
};

// 0x5F9B10 (2 references)
inline const GameAddress GRaceStatus_GetSegmentLength_Calls[] =
{
	0x5F9E8C, 0x5F9EB7,
};

// 0x5F9B90 (5 references)
inline const GameAddress GRaceStatus_GetLapLength_Calls[] =
{
	0x41B66E, 0x5F9C0E, 0x5F9C92, 0x5F9F68, 0x5FAEA0,
};
