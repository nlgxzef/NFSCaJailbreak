#pragma once

#include "Attrib.h"
#include "Defines.h"
#include "UTLCOMIUnknown.h"

struct IPlayer;
struct WWorldPos;

struct ISimable : UTLCOMIUnknown
{
	void* mHandle; // HSIMABLE (UTL::Collections::Instanceable<HSIMABLE__*, ISimable>)

	int GetSimableType() { return VCall<int>(this, 1); } // SimableType
	IPlayer* GetPlayer() { return VCall<IPlayer*>(this, 8); }
	bool IsPlayer() { return VCall<bool>(this, 9); }
	// The arcade's PhysicsObject has one slot more than PC before these (PC: 17, 18, 24; arcade vtable 0x8E37F0)
	AttribInstance* GetAttributes() { return VCall<AttribInstance*>(this, 18); } // Attrib::Instance&
	WWorldPos* GetWPos() { return VCall<WWorldPos*>(this, 19); }
	float* GetPosition() { return VCall<float*>(this, 25); } // UMath::Vector3
	unsigned int GetWorldID() { return VCall<unsigned int>(this, 29); } // WUID (PC: 28)
};

#define _ISimable_mList ADDR(0xA6AC0C)           // UTL::Collections::Instanceable<HSIMABLE__*, ISimable>::mList
#define _ISimable_mListCount ADDR(0xA6AC14)
static_assert(offsetof(ISimable, mHandle) == 8);
