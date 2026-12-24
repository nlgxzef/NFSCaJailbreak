#pragma once

#include "PVehicle.h"
#include "Defines.h"

// EngineRacer (PC 0x705520 constructor, PS3 names), the fields its OnTaskSimulate (PC 0x6FFE60) uses for the clutch
// The clutch: with a gear in, it's disengaged at idle without throttle, slips for 0.05 s when the throttle goes down, then engages,
// after which the engine speed follows the driven wheels (ClutchLimiter, ClutchStiffness)
enum EngineRacerClutchState
{
	CLUTCH_ENGAGED = 0,
	CLUTCH_SLIPPING = 1,
	CLUTCH_DISENGAGED = 2,
};

struct EngineRacer
{
	BYTE Unknown00[0x4C];
	IEngine mIEngine;                   // The IEngine base PVehicle::mEngine points at
	BYTE Unknown54[0x28];
	int mGear;                          // GearID: 0 reverse, 1 neutral, 2 first
	BYTE Unknown80[4];
	float mThrottle;
	BYTE Unknown88[0x5C];
	float mAngularVelocity;             // The engine's, rad/s
	BYTE UnknownE8[4];
	float mTransmissionAngularVelocity; // The driven wheels' through the gearbox, rad/s
	BYTE UnknownF0[0x74];
	float mRPM;
	BYTE Unknown168[0x1C];
	EngineRacerClutchState mClutchState;

	static EngineRacer* FromIEngine(IEngine* Engine) { return (EngineRacer*)((BYTE*)Engine - offsetof(EngineRacer, mIEngine)); }
};

static_assert(offsetof(EngineRacer, mIEngine) == 0x4C, "EngineRacer::mIEngine");
static_assert(offsetof(EngineRacer, mGear) == 0x7C, "EngineRacer::mGear");
static_assert(offsetof(EngineRacer, mThrottle) == 0x84, "EngineRacer::mThrottle");
static_assert(offsetof(EngineRacer, mAngularVelocity) == 0xE4, "EngineRacer::mAngularVelocity");
static_assert(offsetof(EngineRacer, mTransmissionAngularVelocity) == 0xEC, "EngineRacer::mTransmissionAngularVelocity");
static_assert(offsetof(EngineRacer, mRPM) == 0x164, "EngineRacer::mRPM");
static_assert(offsetof(EngineRacer, mClutchState) == 0x184, "EngineRacer::mClutchState");
