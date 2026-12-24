#pragma once

#include "InGameFunctions.h"
#include "Defines.h"

// PS3 symbols, PC layout
struct VinylLayer
{
	Hash vinylPartNameHash;
	BYTE transform[8]; // PackedVinylTransform
	BYTE colors[0x20]; // VinylColor[4]
};

// GVR added a mirror flag after the vinyl hash (FEPlayerCarDB::FillWithPreset reads it)
struct GVRVinylLayer
{
	Hash vinylPartNameHash;
	int Mirror;
	BYTE transform[8];
	BYTE colors[0x20];
};

#define PRESETCAR_NUM_VINYLS 20

struct PresetCarCommon
{
	void* next; // bTNode<PresetCar>
	void* prev;
	char CarTypeName[32];
	char PresetName[32];
	unsigned __int64 FEKey;
	unsigned __int64 VehicleKey;
	unsigned int FilterBits;
	int PhysicsLevel;
	int PartNameHashes[106];
	char customPaintsValid[2];
	BYTE customPaints[2][0x10]; // CarPaintPartRecordPacked
	BYTE AutosculptPoseValues[9][11];
};

struct PCPresetCar : PresetCarCommon
{
	VinylLayer VinylLayers[PRESETCAR_NUM_VINYLS];
};

// Arcade layout (PC: PCPresetCar)
struct PresetCar : PresetCarCommon
{
	GVRVinylLayer VinylLayers[PRESETCAR_NUM_VINYLS];
};

// bTList<PresetCar> at _PresetCarList
struct PresetCarList
{
	PresetCar* head;
	PresetCar* tail;
};

static_assert(sizeof(VinylLayer) == 0x2C);
static_assert(sizeof(GVRVinylLayer) == 0x30);
static_assert(offsetof(PresetCarCommon, PresetName) == 0x28);
static_assert(offsetof(PCPresetCar, VinylLayers) == 0x290);
static_assert(sizeof(PCPresetCar) == 0x600);
static_assert(offsetof(PresetCar, VinylLayers) == 0x290);
static_assert(sizeof(PresetCar) == 0x650);
