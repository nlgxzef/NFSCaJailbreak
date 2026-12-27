#pragma once

#include "Defines.h"
#include "UTLCOMIUnknown.h"

struct IVehicleAI;
struct ISimable;
struct DraftState;

// PS3 symbols
enum DriverClass
{
	DRIVER_HUMAN = 0,
	DRIVER_TRAFFIC = 1,
	DRIVER_COP = 2,
	DRIVER_RACER = 3,
	DRIVER_NONE = 4,
	DRIVER_NIS = 5,
	DRIVER_REMOTE = 6,
	DRIVER_REMOTE_RACER = 7,
	DRIVER_GHOST = 8,
};

struct IVehicle : UTLCOMIUnknown
{
	bool IsActive() { return VCall<bool>(this, 39); } // Not for cars waiting to be used, like traffic
	bool IsStaging() { return VCall<bool>(this, 9); }
	DriverClass GetDriverClass() { return VCall<DriverClass>(this, 27); } // PC: PVehicle::GetDriverClass, this[36]
	const char* GetVehicleName() { return VCall<const char*>(this, 23); }
	Hash GetVehicleKey() { return VCall<Hash>(this, 24); }
	ISimable* GetSimable() { return VCall<ISimable*>(this, 2); } // PC: PVehicle::GetSimable
	float GetSpeed() { return VCall<float>(this, 41); }
	IVehicleAI* GetAIVehiclePtr() { return VCall<IVehicleAI*>(this, 48); }
	DraftState* GetDraftState() { return VCall<DraftState*>(this, 61); }
};

#define IVehicle_IHandle ADDR(0x402160)
