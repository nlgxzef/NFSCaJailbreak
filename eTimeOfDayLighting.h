#pragma once

#include "Attrib.h"
#include "VideoSettings.h"

// PS3 symbols (pointer at _eTimeOfDayLighting), PC and arcade layout
struct eTimeOfDayLighting
{
	float UpdateRate;
	int UpdateDirection;
	float CurrentTimeOfDay; // 0 to 1
	float SunAzimuth;
	float Latitude;
	float pad14[3];
	eLightingParams Current;
	AttribInstance LightingSets[NUM_TODLIGHTING_SETS]; // Attrib::Gen::timeofdaylighting, eTimeOfDayLightingSet
	float OvercastValue;
	float SunBlend; // 1 - (clamp(SunDirection.z, 0.25, 0.5) - 0.25) * 4: 0 = high sun sets, 1 = low sun sets
	float pad148[2];
	bVector4 SunPosition;
	bVector4 SunDirection;
};

static_assert(offsetof(eTimeOfDayLighting, CurrentTimeOfDay) == 8);
static_assert(offsetof(eTimeOfDayLighting, Current) == 0x20);
static_assert(offsetof(eTimeOfDayLighting, LightingSets) == 0xC0);
static_assert(offsetof(eTimeOfDayLighting, OvercastValue) == 0x140);
static_assert(offsetof(eTimeOfDayLighting, SunDirection) == 0x160);

#define ETIMEOFDAYLIGHTING_UPDATETIME ADDR(0x7773E0) // void __thiscall eTimeOfDayLighting::UpdateTime() (PC: 0x7F1080)
// UpdateTime bounces the clock between Limit and 1 - Limit: 0.35 in the front end (game flow state 3), 0.05 elsewhere ([TimeOfDay] FEMin/FEMax, WorldMin/WorldMax)
#define ETIMEOFDAYLIGHTING_UPDATETIME_FE_LIMIT ADDR(0x7773F4)    // mov [esp+10h], 0.35
#define ETIMEOFDAYLIGHTING_UPDATETIME_WORLD_LIMIT ADDR(0x7773FE) // mov [esp+10h], 0.05
#define ETIMEOFDAYLIGHTING_UPDATE ADDR(0x777600) // void __thiscall eTimeOfDayLighting::Update(float overcastValue) (PC: 0x7F12A0)
#define ETIMEOFDAYLIGHTING_UPDATETIME_CALL ADDR(0x6DB7D1) // render setup

void __fastcall eTimeOfDayLighting_UpdateTime_Hook(eTimeOfDayLighting* TOD, void*);
