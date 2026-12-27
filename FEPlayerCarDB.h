#pragma once

#include "InGameFunctions.h"
#include "Attrib.h"
#include "Defines.h"
#include "FECarRecord.h"
#include "FECustomizationRecord.h"

// PS3 symbols, Arcade layout
#define FEPLAYERCARDB_NUM_CARS 200
#define FEPLAYERCARDB_NUM_CUSTOMIZATIONS 75
#define FEPLAYERCARDB_NUM_CAREER_RECORDS 10

struct FECareerRecord
{
	BYTE Handle; // -1 = free
	BYTE Unknown[0x33]; // Impound, heat, bounty, pursuits, infractions
};

struct FEPlayerCarDB
{
	FECarRecord CarTable[FEPLAYERCARDB_NUM_CARS];
	FECustomizationRecord Customizations[FEPLAYERCARDB_NUM_CUSTOMIZATIONS];
	FECareerRecord CareerRecords[FEPLAYERCARDB_NUM_CAREER_RECORDS];
	BYTE CarParts[0x9470]; // FELinkedPool<FECarPartRecord, ..., 9500>
	BYTE Vinyls[0x4C90]; // FELinkedPool<FEVinylRecord, ..., 700>
	unsigned int SoldHistoryBounty;
	WORD SoldHistoryNumEvadedPursuits;
	WORD SoldHistoryNumBustedPursuits;
	BYTE SoldHistoryUnservedInfractions[16];
	BYTE SoldHistoryServedInfractions[16];
	bool mInitializingCarStable;
};

static_assert(sizeof(FECareerRecord) == 0x34);
static_assert(offsetof(FEPlayerCarDB, Customizations) == 10400);
static_assert(offsetof(FEPlayerCarDB, CareerRecords) == 95600);
static_assert(sizeof(FEPlayerCarDB) == 0x23FA4 + FEPLAYERCARDB_NUM_CARS * 32); // PS3 + GVR's car record bytes

#define ATTRIB_COLLECTION_PRESETRIDES 0x54302239        // frontend parent of preset rides
#define ATTRIB_COLLECTION_SKINNEDRIDES 0x1B676B66       // frontend parent of skinned rides
#define ATTRIB_COLLECTION_FRONTEND_DEFAULT 0xEEC2271A   // frontend "default"

// Attrib::Gen::pvehicle layout (only the fields used here, no PS3 names)
struct PVehicleLayout
{
	BYTE Unknown0[16];
	AttribRefSpec frontend;
	BYTE Unknown1[4];
	char* MODEL; // CarPartDB car type name (PS3 VehicleSystem::GetCarType)
	char* CollectionName; // FECarRecord::GetDebugName (PC: 0x4AE320, arcade: 0x485880), the name unlocks use
};

// Attrib::Gen::frontend layout (only the fields used here, no PS3 names)
struct FrontendLayout
{
	BYTE Unknown0[48];
	unsigned int DefaultCarHandle; // "default" collection
};

static_assert(offsetof(PVehicleLayout, frontend.mCollectionKey) == 20);
static_assert(offsetof(PVehicleLayout, MODEL) == 32);
static_assert(offsetof(PVehicleLayout, CollectionName) == 36);

inline FECarRecord*(__thiscall* FEPlayerCarDB_CreateNewCarRecord)(FEPlayerCarDB* CarDB) = (FECarRecord*(__thiscall*)(FEPlayerCarDB*))ADDR(0x490B30);
inline FECarRecord*(__thiscall* FEPlayerCarDB_CreateNewPresetCar)(FEPlayerCarDB* CarDB, Hash PresetHash) = (FECarRecord*(__thiscall*)(FEPlayerCarDB*, Hash))ADDR(0x4A7B50);

FECarRecord* FEPlayerCarDB_CreateCarRecord(FEPlayerCarDB* CarDB, Hash FrontendKey, Hash PVehicleKey);
void FEPlayerCarDB_Default(FEPlayerCarDB* CarDB);
FECarRecord* FEPlayerCarDB_FindCarRecordByHandle(FEPlayerCarDB* CarDB, DWORD Handle);
inline injector::hook_back<DWORD(__thiscall*)(FEPlayerCarDB* CarDB)> hb_FEPlayerCarDB_GetDefaultCar;
DWORD __fastcall FEPlayerCarDB_GetDefaultCar_Hook(FEPlayerCarDB* CarDB);

// FEPlayerCarDB (PC: 0x49C020 GetCarRecordByHandle, 0x4BA580 BuildRideForPlayer)
#define _FEPlayerCarDB_GetCarRecordByHandle ADDR(0x475C80)
#define FEPLAYERCARDB_BUILDRIDEFORPLAYER_CALLS { ADDR(0x49A3E8), ADDR(0x5BFA79), ADDR(0x5C142A), ADDR(0x5C28BF), ADDR(0x5C291D), ADDR(0x5C505C) }
inline void(__thiscall* FEPlayerCarDB_BuildRideForPlayer)(FEPlayerCarDB* CarDB, unsigned int Handle, int Player, void* Ride) = (void(__thiscall*)(FEPlayerCarDB*, unsigned int, int, void*))ADDR(0x490D70);

// Customization records
#define _FEPlayerCarDB_GetCustomizationRecordByHandle ADDR(0x476130)

#define FEPLAYERCARDB_WRITERECORDINTOPHYSICS_CALL ADDR(0x5BFC4D) // 0x4850D0: car select stats

inline bool(__thiscall* FEPlayerCarDB_WriteRecordIntoPhysics)(FEPlayerCarDB* CarDB, unsigned int Handle, void* PVehicle) = (bool(__thiscall*)(FEPlayerCarDB*, unsigned int, void*))ADDR(0x4850D0);

inline FECarRecord*(__thiscall* FEPlayerCarDB_GetCarRecordByHandle)(FEPlayerCarDB* CarDB, unsigned int Handle) = (FECarRecord*(__thiscall*)(FEPlayerCarDB*, unsigned int))ADDR(0x475C80); // Hooked with ArcadePresets

FECarRecord* __fastcall FEPlayerCarDB_GetCarRecordByHandle_Hook(FEPlayerCarDB* CarDB, void*, unsigned int Handle);
void __fastcall FEPlayerCarDB_BuildRideForPlayer_Hook(FEPlayerCarDB* CarDB, void*, unsigned int Handle, int Player, void* Ride);

FECustomizationRecord* __fastcall FEPlayerCarDB_GetCustomizationRecordByHandle_Hook(FEPlayerCarDB* CarDB, void*, unsigned int Handle);

bool __fastcall FEPlayerCarDB_WriteRecordIntoPhysics_Hook(FEPlayerCarDB* CarDB, void*, unsigned int Handle, void* PVehicle);

// 0x4845C0 (4 references)
inline const GameAddress FEPlayerCarDB_GetDefaultCar_Calls[] =
{
	0x48A443, 0x49A3D6, 0x4A82C2, 0x5B56A0,
};
