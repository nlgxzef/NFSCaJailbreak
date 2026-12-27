#pragma once

#include "Defines.h"
#include "GIcon.h"
#include "MinimapIcons.h"

// PS3 symbols, Arcade offsets (PS3: mNumIcons at 0x2FC, mIcons at 0x304, mCarIconScale at 0x320, PC: 796)
struct GManager
{
	BYTE Unknown0[0x2F8];
	unsigned int mNumIcons;
	BYTE Unknown2FC[4];
	GIcon** mIcons;
	BYTE Unknown304[0x20];
	float mCarIconScale; // Pulsing scale of the car icons, GManager::UpdateCarIcons
	float mCarIconPulseDirection;
};

static_assert(offsetof(GManager, mNumIcons) == 0x2F8);
static_assert(offsetof(GManager, mIcons) == 0x300);
static_assert(offsetof(GManager, mCarIconScale) == 804);

inline GIcon*(__thiscall* GManager_AllocIcon)(GManager* Manager, short IconType, const float* Position, float Rotation, bool Disposable) = (GIcon*(__thiscall*)(GManager*, short, const float*, float, bool))ADDR(0x5E0CD0);

inline void(__thiscall* GManager_RefreshRandomEncounterIcons)(GManager* Manager, const float* Position) = (void(__thiscall*)(GManager*, const float*))ADDR(0x5EC500);
inline injector::hook_back<decltype(GManager_RefreshRandomEncounterIcons)> hb_GManager_RefreshRandomEncounterIcons;
void __fastcall GManager_RefreshRandomEncounterIcons_Hook(GManager* Manager, void*, const float* Position);

inline unsigned int(__thiscall* GManager_RefreshBinTriggers)(GManager* Manager) = (unsigned int(__thiscall*)(GManager*))ADDR(0x5E0BF0); // (PC 0x626EB0)
#define GMANAGER_REFRESHBINTRIGGERS_CALL_POSTSTART ADDR(0x5FFB21) // GManager::PostStartActivities
#define GMANAGER_REFRESHBINTRIGGERS_CALL_SETBIN ADDR(0x5FF459) // (PC 0x648E70)

void GManager_RefreshTriggerAvailability();

unsigned int __fastcall GManager_RefreshBinTriggers_Hook(GManager* Manager, void*);

// Arcade addresses (PC addresses in brackets)
inline int(__thiscall* GManager_GatherVisibleIcons)(void* Manager, void** Icons, void* Player) = (int(__thiscall*)(void*, void**, void*))ADDR(0x5D9540); // (0x61DEA0) GIcon**, IPlayer*

#define _GManager_AddIconForTrackMarker_Callbacks { ADDR(0x5EE9E0), ADDR(0x5F19B9) } // push 0x699060 (returns true) in RefreshTrackMarkerIcons and InitializeVaults
#define GMANAGER_HIDEPURSUITBREAKERICON_CALL ADDR(0x634944) // EBreakerStopCops::~EBreakerStopCops, GVR calls an empty function

bool GManager_AddIconForTrackMarker(TrackPositionMarker* Marker, Hash Tag);
void __fastcall GManager_HidePursuitBreakerIcon(GManager* Manager, void*, const float* Position, float Radius);

inline void(__stdcall* GManager_GetPlayerPursuitInterfaces)(void** Pursuit, void** Perpetrator) = (void(__stdcall*)(void**, void**))ADDR(0x5E3A00); // AIPursuit*, IPerpetrator* (0x62A9A0)
