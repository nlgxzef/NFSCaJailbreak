#pragma once

#include "Defines.h"
#include "UTLCOMIUnknown.h"

struct IVehicle;

// PS3 symbols
enum eWingmanRole
{
	ROLE_UNKNOWN = 0,
	ROLE_LEADER = 1,
	ROLE_BLOCKY = 2,
	ROLE_PATHY = 3,
	ROLE_SPEEDY = 4, // Drafter
};

struct IWingman : UTLCOMIUnknown
{
	IVehicle* GetLeader() { return VCall<IVehicle*>(this, 1); }
	eWingmanRole GetWingmanRole() { return VCall<eWingmanRole>(this, 3); }
	bool GetIsWingmanActivated() { return VCall<bool>(this, 5); }
	bool GetIsActivationAllowed() { return VCall<bool>(this, 7); }
	void* GetWingmanTarget() { return VCall<void*>(this, 11); }
};

#define IWingman_IHandle ADDR(0x403270)          // PC: IWingman::IHandle

#define _IWingman_ListBegin ADDR(0xA6ABF4)       // IWingman** UTL::Collections::Listable<IWingman, 2>::_mTable
#define _IWingman_ListCount ADDR(0xA6ABFC)
