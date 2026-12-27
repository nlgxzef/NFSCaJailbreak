#pragma once

#include "Defines.h"

// PS3 symbols, same layout on PC and Arcade
struct NavCookie
{
	float Left[2];
	float Right[2];
	float Forward[2];
	float Length;
	float Curvature;
	float LeftOffset;
	float RightOffset;
	unsigned int Flags;
	float LineParam;
	float Centre[3];
	unsigned short SegmentParameter;
	unsigned short SegmentNumber : 15;
	unsigned short SegmentNodeInd : 1;
};
static_assert(sizeof(NavCookie) == 0x40);

// PS3 symbols, PC layout (only the start). Arcade has one more bool, a side route filter at +92 (rejects segments with flag 0x800 in 0x78D790),
// so on Arcade bDecisionFilter is +93, bCookieTrail +94, bOccludedFromBehind +95, bAvoidableAhead +96, bAvoidableAheadCrashed +97; the ints from nRoadOcclusion on are the same.
struct WRoadNav
{
	void* vtable;
	int nBestLineIndex;
	int nCookieIndex;
	void* pCookieTrail;
	NavCookie mCurrentCookie;
	float mOutOfBounds;
	int mBestLineCounter;
	bool fValid;
	bool bRaceFilter;
	bool bTrafficFilter;
	bool bCopFilter;
	bool bDecisionFilter;
	bool bCookieTrail;
	bool bOccludedFromBehind;
	bool bAvoidableAhead;
	bool bAvoidableAheadCrashed;
	int nRoadOcclusion;
	int nAvoidableOcclusion;
	float fOccludingTrailSpeed;
	float fAvoidableAheadExtent;
	int fNavType; // WRoadNav::ENavType
	int fPathType; // WRoadNav::EPathType
	int fLaneType; // WRoadNav::ELaneType
	void* pAIVehicle;
	float fVehicleHalfWidth;
	char fNodeInd;
	char fBoundPosWidth;
	short fSegmentInd;
	BYTE Unknown8C[0x320 - 0x8C]; // PS3: 0x30C bytes
};

int WRoadNav_GetSideRouteShortcutNumber(WRoadNav* Nav); // PC 0x7ED2A0 (GVR removed it): the side route's segment fIndex, -1 if not on one

inline void(__thiscall* WRoadNav_WRoadNav)(void* RoadNav) = (void(__thiscall*)(void*))ADDR(0x7860F0);
inline void(__thiscall* WRoadNav_dtWRoadNav)(void* RoadNav) = (void(__thiscall*)(void*))ADDR(0x77A9D0);
inline void(__thiscall* WRoadNav_SetPathType)(void* RoadNav, int PathType) = (void(__thiscall*)(void*, int))ADDR(0x773FA0);
inline void(__thiscall* WRoadNav_InitAtPoint)(void* RoadNav, float* Position, float* Direction, int ForceCenterLane, float DirectionWeight) = (void(__thiscall*)(void*, float*, float*, int, float))ADDR(0x78E2A0);
inline void(__thiscall* WRoadNav_IncNavPosition)(void* RoadNav, float Distance, float* To, int Unknown1, int Unknown2) = (void(__thiscall*)(void*, float, float*, int, int))ADDR(0x78BC10);
static_assert(offsetof(WRoadNav, fValid) == 0x58);
static_assert(offsetof(WRoadNav, fNavType) == 0x74);
static_assert(offsetof(WRoadNav, fSegmentInd) == 0x8A);
