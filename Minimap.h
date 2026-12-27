#pragma once

#include "Defines.h"
#include "FEObject.h"
#include "HudElement.h"
#include "IPlayer.h"
#include "IVehicle.h"
#include "Interfaces.h"

struct Minimap : HudElement
{
	BYTE StaticMiniMapItems[8]; // bTList<MiniMapItem>
	FEObject* TrackmapLayout;
	FEObject* TrackmapArt[4]; // FEMultiImage*
	FEVector2 TrackmapArtUVs[4][2];
	FEObject* TrackmapNorth; // FEImage*
	FEObject* mBacking;
	FEObject* mPlayerCarPulse;
	FEObject* mPlayerCarIndicator;
	FEObject* mPlayerCarIndicator2; // FEImage*
	FEObject* mWingmanIndicator; // FEImage*
	float mSpeedZoomScale;
	float mChoppedSectionSize;
	float mPolyRotation;
	float mOuterGroupScale;
	FEVector2 mTrackTargetNormalized;
	FEVector3 mTrackMapCentre;
	float mTrackMapWidth;
	float mTrackMapHeight;
	int mFlashCounter; // 0-8
	int mNorthUp; // DAL 5043
	bool Unknown208;
	unsigned int mNumPoolArtUsed; // Pool slots used this frame
	FEObject* mPoolArt[20]; // PLAYERCARINDICATOR clones, shared by racers and gameplay icons (PC: 30)
	int mNumGVRFinishLineArt; // GVR: checkpoint banner icons
	FEObject* mFinishLineArt[12]; // MINIMAP_ICON_FINISHLINE clones, one for each GVR checkpoint banner. PC only has one (mRaceRouteFinishLine).
	FEObject* mRaceIconsGroup; // RACE_ICONS_GROUP_FADER
	FEObject* mIconFlash; // FEImage 0xE874A881
	void* mLoadedTrackLineMesh; // FatLineMesh*, the race route
	Hash mLoadedTrackEventHash;
	void* mMapMask; // TextureInfo*
	bool mRenderRaceRoute;
	unsigned int mPathFinderHeadTrail; // Newest scout trail square (ResetPathFinderTrails 0x576A10)
};

static_assert(offsetof(Minimap, TrackmapNorth) == 0x84);
static_assert(offsetof(Minimap, mNumPoolArtUsed) == 0xD4);
static_assert(offsetof(Minimap, mPoolArt) == 0xD8);
static_assert(offsetof(Minimap, mRaceIconsGroup) == 0x15C);
static_assert(offsetof(Minimap, mIconFlash) == 0x160);
static_assert(offsetof(Minimap, mNumGVRFinishLineArt) == 0x128);
static_assert(offsetof(Minimap, mLoadedTrackEventHash) == 0x168);
static_assert(offsetof(Minimap, mRenderRaceRoute) == 0x170);
static_assert(offsetof(Minimap, mPathFinderHeadTrail) == 0x174);

#define MINIMAP_UPDATE_CLEARREMAININGART ADDR(0x58AF4B) // Minimap::Update -> Minimap::ClearRemainingPlayerCarArt
#define MINIMAP_ICONFLASH_TYPE 17 // GIcon type whose flash bit stays on without a GPS route

inline void(__thiscall* Minimap_UpdateElementArt)(Minimap* Map, float* Position, float* Direction, FEObject* Object, bool Flash, bool FadeOutside) = (void(__thiscall*)(Minimap*, float*, float*, FEObject*, bool, bool))ADDR(0x576B10); // (0x5D1F80) Flash: kept on the ring edge with the flash image, FadeOutside: fades and hides icons past the ring
inline void(__thiscall* Minimap_ClearRemainingArt)(Minimap* Map) = (void(__thiscall*)(Minimap*))ADDR(0x576A60); // (0x5D1ED0)

void __fastcall Minimap_ClearRemainingArt_Hook(Minimap* Map, void*);

#define MINIMAP_NUM_PATHFINDER_TRAILS 30
#define _Minimap_mPathFinderTrails ADDR(0xA0B6B8) // PathFinderTrail[30] (PC: 0xA97E38)
#define MINIMAP_PATHFINDER_TRAIL_SPACING 25.0f // PC flt_9D5C78
#define MINIMAP_PATHFINDER_TRAIL_TEXTURE "MINIMAP_ICON_WINGMAN_TRAIL"
#define MINIMAP_PATHFINDER_TRAIL_COLOR 0xFF9BFF41 // PC Minimap ctor
#define MINIMAP_POOL_ART_DEPTH 10.0f // Clones are drawn behind the source (the arcade ctor's pool clones, PC flt_9C6BF0)
#define MINIMAP_CTOR_CALL ADDR(0x58EBA9) // FEngHud::FEngHud -> Minimap::Minimap(const char* Package, int)
inline Minimap*(__thiscall* Minimap_Minimap)(Minimap* Map, const char* PackageName, int Unknown) = (Minimap*(__thiscall*)(Minimap*, const char*, int))ADDR(0x58A670); // (0x5E49E0)
inline void(__thiscall* Minimap_ResetPathFinderTrails)(Minimap* Map) = (void(__thiscall*)(Minimap*))ADDR(0x576A10); // (0x5D1E10)

inline injector::hook_back<decltype(Minimap_Minimap)> hb_Minimap_Minimap;
Minimap* __fastcall Minimap_Minimap_Hook(Minimap* Map, void*, const char* PackageName, int Unknown);

// --- Finish line ([HUD] MinimapFinishLine) ---
// GVR replaced PC's finish line icon (Minimap::UpdateRaceElements 0x5E1AF0, positioned by UpdateRaceRoute) with an icon for each of its own checkpoint banners
#define MINIMAP_UPDATE_RACEELEMENTS_CALL ADDR(0x58AF44) // Minimap::Update -> Minimap::UpdateRaceElements
#define MINIMAP_GETNUMGVRBANNERS_CALL ADDR(0x585AA7) // Minimap::UpdateRaceRoute, number of MINIMAP_ICON_FINISHLINE clones
inline void(__thiscall* Minimap_UpdateRaceElements)(Minimap* Map) = (void(__thiscall*)(Minimap*))ADDR(0x585480); // GVR's
inline void(__thiscall* Minimap_UpdateMiniMapItems)(Minimap* Map) = (void(__thiscall*)(Minimap*))ADDR(0x57D030); // (0x5D9060)

#define MINIMAP_FINISHLINE_COLOR_LAPS_LEFT 0xFF00FF00 // ([HUD] MinimapFinishLineLapColor) GVR's green for a banner that isn't the finish yet (0x58550D)

void __fastcall Minimap_UpdateRaceElements_Hook(Minimap* Map, void*);
int Minimap_GetNumGVRBanners_Hook();

// --- AI racer color ([HUD] MinimapRacerColor) ---
#define MINIMAP_AIRACER_COLOR ADDR(0x57CEB8) // Minimap::UpdateAiRacerElements, mov ebp, 0xFF8797A4 (grey)
#define MINIMAP_AIRACER_COLOR_PC 0xFFF29000 // Orange

#define MINIMAP_UPDATE_CALL ADDR(0x58D952) // FEngHud::Update -> Minimap::Update(IPlayer*, float, float)
#define MINIMAP_UPDATE_AIRACERELEMENTS_CALL ADDR(0x58AF2E) // Minimap::Update -> Minimap::UpdateAiRacerElements(VEHICLE_AIRACERS, IVehicle*)
inline injector::hook_back<void(__thiscall*)(Minimap* Map, IPlayer* Player, float Scale, float DeltaTime)> hb_Minimap_Update;
inline injector::hook_back<void(__thiscall*)(Minimap* Map, eVehicleList List, IVehicle* Vehicle)> hb_Minimap_UpdateAiRacerElements;
static_assert(offsetof(Minimap, mPlayerCarPulse) == 0x8C);
static_assert(offsetof(Minimap, mPlayerCarIndicator) == 0x90);
static_assert(offsetof(Minimap, mTrackMapCentre) == 0xB4);

void __fastcall Minimap_UpdateAiRacerElements_Hook(Minimap* Map, void*, eVehicleList List, IVehicle* Vehicle);

void __fastcall Minimap_Update_Hook(Minimap* Map, void*, IPlayer* Player, float Scale, float DeltaTime);
