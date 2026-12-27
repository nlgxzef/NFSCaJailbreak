#pragma once

#include "FEngHud.h"
#include "FEObject.h"
#include "Defines.h"
#include "ISimable.h"

// --- Scout trail ([HUD] ScoutTrail) ---
// PC's Minimap::UpdatePathFinderElements (0x5D9190, called at the end of Minimap::Update) drops a green square on the minimap every 25 m behind
// an activated scout wingman (role 3) while it drives a shortcut it hasn't left yet, 30 at most. GVR removed it, the call, the 30 clones in
// the Minimap ctor and WRoadNav::GetSideRouteShortcutNumber. Still there: the array (Minimap::mPathFinderTrails), ResetPathFinderTrails
// and the alpha loop in the minimap's render (0x576E80), and the texture in GLOBAL\INGAMEA.BUN.
struct PathFinderTrail
{
	float Position[2]; // bVector2
	float Direction[2];
	FEObject* Art; // mPathFinderElementArt
};
static_assert(sizeof(PathFinderTrail) == 20);
inline void(__cdecl* GetVehicleVectors)(float* Position, float* Direction, ISimable* Simable) = (void(__cdecl*)(float*, float*, ISimable*))ADDR(0x57C9A0); // (0x5D89B0) bVector2s

inline int(*GvrCheckpoints_GetNumBanners)() = (int(*)())ADDR(0x5CF9A0);

#define PURSUITBREAKER_ICON_COLOR 0xFFFF795F

// PS3 symbols, the map's 0x34146 chunk
struct TrackPositionMarker
{
	TrackPositionMarker* Next; // bTNode
	TrackPositionMarker* Prev;
	Hash NameHash;
	int Param;
	float Position[3];
	int TrackNumber;
	WORD Angle; // 0x10000 = 360 degrees
	BYTE Unknown22[0xE];
};

static_assert(offsetof(TrackPositionMarker, NameHash) == 0x8);
static_assert(offsetof(TrackPositionMarker, Position) == 0x10);
static_assert(offsetof(TrackPositionMarker, Angle) == 0x20);
static_assert(sizeof(TrackPositionMarker) == 0x30);
