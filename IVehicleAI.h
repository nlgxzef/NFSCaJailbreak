#pragma once

#include "Defines.h"
#include "UTLCOMIUnknown.h"

struct IVehicle;

struct IVehicleAI : UTLCOMIUnknown
{
	IVehicle* GetVehicle() { return VCall<IVehicle*>(this, 2); }
	void* GetPathFinder() { return VCall<void*>(this, 19); } // AIPathFinder*
	void* GetTarget() { return VCall<void*>(this, 26); } // AITarget*
	float GetDriveSpeed() { return VCall<float>(this, 14); } // AIVehicle::mDriveSpeed, the speed the AI drives toward
	bool IsSimplePhysicsActive() { return VCall<bool>(this, 42); } // AIVehicle::IsSimplePhysicsActive (0x406040, PC: 0x40A180), 41 EnableSimplePhysics, 43 DisableSimplePhysics
	void* GetDriveToNav() { return VCall<void*>(this, 19); } // WRoadNav*, same slot as GetPathFinder (AIVehicle::mDriveToNav)
	IVehicle* GetWingman() { return VCall<IVehicle*>(this, 50); } // AIVehicleRacecar::GetWingman (arcade 0x4072F0, PC AIVehicle::GetWingman 0x43BDC0)
	float GetPercentRaceComplete() { return VCall<float>(this, 68); } // 0 - 100 (arcade 0x406CA0: GRacerInfo, PC DriftScoring::UpdateScore vtable+0x110)
};

#define IVehicleAI_IHandle ADDR(0x401BC0)        // PC: IVehicleAI::IHandle
