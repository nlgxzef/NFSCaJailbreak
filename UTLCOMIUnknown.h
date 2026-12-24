#pragma once

#include "UTL.h"

struct UTLCOMIUnknown
{
	void* vtable;
	void* _mCOMObject; // UTL::COM::Object*, its interface list (_IList) comes first

	void* Find(DWORD IHandle) { return UTL_COM_Object_IList_Find(_mCOMObject, (void*)IHandle); }
};
static_assert(sizeof(UTLCOMIUnknown) == 8); // IVehicleAI at 0x44, IInput at 0x4C
