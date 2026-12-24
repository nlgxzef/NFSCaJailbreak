#pragma once

#include "InGameFunctions.h"
#include "Defines.h"

// PS3 symbols
enum CarUsageType
{
	CAR_USAGE_TYPE_RACING = 0,
	CAR_USAGE_TYPE_COP = 1,
	CAR_USAGE_TYPE_TRAFFIC = 2,
	CAR_USAGE_TYPE_WHEELS = 3,
	CAR_USAGE_TYPE_UNIVERSAL = 4,
};

// PS3 symbols, same layout on PC and Arcade
struct CarTypeInfo
{
	char CarTypeName[16];
	char BaseModelName[16];
	char GeometryFilename[32];
	char ManufacturerName[16];
	Hash CarTypeNameHash;
	BYTE Unknown54[0x3C]; // HeadlightFOV to InCarSteeringWheelRenderingOffset
	int Type;
	CarUsageType UsageType;
	Hash CarMemTypeHash;
	BYTE Unknown9C[0x34]; // MaxInstances to DefaultBasePaint
};

static_assert(offsetof(CarTypeInfo, CarTypeNameHash) == 80);
static_assert(offsetof(CarTypeInfo, UsageType) == 148);
static_assert(sizeof(CarTypeInfo) == 208);

// PS3 symbols, the start has the same layout on Arcade (constructor 0x76FE70, UpdateCarParts 0x764720)
struct CarRenderInfo
{
	BYTE Unknown000[0x370];
	float AABBMin[4]; // x: length, y: width, z: height
	float AABBMax[4];
	BYTE Unknown390[0x60]; // ModelOffset to CarbonHood
	void* pRideInfo; // RideInfo*
	CarTypeInfo* pCarTypeInfo;
};

static_assert(offsetof(CarRenderInfo, AABBMin) == 880);
static_assert(offsetof(CarRenderInfo, AABBMax) == 896);
static_assert(offsetof(CarRenderInfo, pCarTypeInfo) == 1012);

// Pickups and wagons are up to 5.2 m long, campers, vans and ambulances 5.5 to 5.7, trucks 6.6 and up.
#define LARGE_TRAFFIC_MIN_LENGTH 5.35f
bool CarRenderInfo_IsLargeTraffic(CarRenderInfo* RenderInfo);

// CarRenderInfo (arcade 0x27C more than PC before these)
#define CARRENDERINFO_HEADLIGHT_COLOUR 0x1760 // unsigned int, ABGR (PC: 0x14E4)
#define CARRENDERINFO_LIGHT_STATE 0x333C    // Light flags, 1 and 2 = headlights on (PC: 0x30C0)
