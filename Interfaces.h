#pragma once

#include "InGameFunctions.h"
#include "Defines.h"
#include "IPlayer.h"
#include "ISimable.h"
#include "IVehicleAI.h"
#include "IWingman.h"
#include "UTL.h"
#include "UTLCOMIUnknown.h"

// --- UTL::COM interfaces (PS3 symbols; PC and Arcade: IUnknown is 8 bytes, PS3: 0x10) ---
// Slots are PC/Arcade vtable indices. Names come from the PC ports, unnamed slots are called with VCall where they're used.

struct IPlayer;
struct IVehicle;
struct GRacerInfo;
struct AttribInstance;
struct AttribCollection;
struct WWorldPos;

// PS3 symbols, same layout on PC and Arcade
struct DraftState
{
	bool draftAllowed;
	bool inDraftZone;
	bool inPullZone;
	bool inStableZone;
	bool onSide;
	bool isRight;
	bool isClose;
	float simTimeEnteredDraftZone;
	float timeInDraftZone;
	float draftSlingshotMultiplier;
	struct ISimable* leadDrafter;
	float draftValue;
	float distanceToDraftZone;
};

static_assert(offsetof(DraftState, draftValue) == 0x18);
static_assert(sizeof(DraftState) == 0x20);

// SimableType (PS3 symbols)
enum SimableType
{
	SIMABLE_INVALID = 0,
	SIMABLE_VEHICLE = 1,
	SIMABLE_SMACKABLE = 2,
	SIMABLE_EXPLOSION = 3,
	SIMABLE_HUMAN = 4,
	SIMABLE_WEAPON = 5,
	SIMABLE_NEWTON = 6,
	SIMABLE_SENTRY = 7,
	SIMABLE_FRAGMENT = 8,
};

// WWorldPos (PS3 symbols, same layout on PC and Arcade): the world collision face under an object
struct WWorldPos
{
	BYTE fFace[0x30]; // WCollisionTri
	unsigned int Flags; // fUsageCount, fMissCount, fFaceValid
	float fYOffset;
	const AttribCollection* fSurface; // simsurface
};

static_assert(sizeof(WWorldPos) == 0x3C);

// PS3 symbols
enum eVehicleList
{
	VEHICLE_ALL = 0,
	VEHICLE_PLAYERS = 1,
	VEHICLE_AI = 2,
	VEHICLE_AIRACERS = 3,
	VEHICLE_AICOPS = 4,
	VEHICLE_AITRAFFIC = 5,
	VEHICLE_RACERS = 6,
	VEHICLE_REMOTE = 7,
	VEHICLE_INACTIVE = 8,
	VEHICLE_TRAILERS = 9,
	VEHICLE_ACTIVERACERS = 10,
	VEHICLE_GHOST = 11,
	VEHICLE_MAX = 12,
};

// UTL::Collections::ListableSet<IVehicle, 30, eVehicleList, 12>::_mLists
struct VehicleList
{
	void* vtable;
	IVehicle** Vehicles;
	unsigned int Capacity;
	unsigned int Count;
	IVehicle* Storage[30];
};

static_assert(sizeof(VehicleList) == 0x88);

#define _VehicleLists ADDR(0xA676E0) // VehicleList[VEHICLE_MAX]
inline VehicleList& GetVehicleList(eVehicleList List) { return ((VehicleList*)_VehicleLists)[List]; }

struct IInput : UTLCOMIUnknown
{
	void ClearInput() { VCall(this, 1); }
	float GetControlGas() { return VCall<float>(this, 3); }
	float GetControlClutch() { return VCall<float>(this, 8); }
	void SetControlGas(float Gas) { VCall<void, float>(this, 11, Gas); }
	void SetControlBrake(float Brake) { VCall<void, float>(this, 12, Brake); }
};

struct IInputPlayer : UTLCOMIUnknown
{
};

// AIWingman (ctor 0x42BAE0, PC 0x437980), the object the IWingman list points to
struct AIWingman : IWingman
{
	IVehicle* mLeader; // GetLeader
	IVehicle* mVehicle; // The wingman's own car
};
static_assert(offsetof(AIWingman, mVehicle) == 0xC);

struct ICrewMgr : UTLCOMIUnknown
{
	// AICrewManager::SpawnPlayerWingman(IVehicle*, eWingmanRole, PresetHash, Position, Direction)
	void SpawnPlayerWingman(IVehicle* Vehicle, eWingmanRole Role, int PresetHash, void* Position, void* Direction) { VCall<void, IVehicle*, eWingmanRole, int, void*, void*>(this, 1, Vehicle, Role, PresetHash, Position, Direction); }
};

// --- Sim objects (PS3 symbols; PC and Arcade layout: PS3 has bigger interface and Sim::Object bases) ---

// Behavior and VehicleBehavior, PS3: 0x50 bytes
struct VehicleBehavior
{
	BYTE SimObject[0x24]; // Sim::Object: Sim::IServiceable, UTL::COM::Object, Sim::ITaskable, mTaskCount, mServiceCount
	bool mPaused;
	void* mOwner; // PhysicsObject*
	ISimable* mIOwner;
	BYTE Unknown30[0x14]; // mMechanic, mSignature, mPriority, mProfile, VehicleBehavior
};

// AIVehicle: VehicleBehavior, IVehicleAI, IInput, ... (PS3: IVehicleAI at 0x50, IInput at 0x60)
struct AIVehicle : VehicleBehavior, IVehicleAI, IInput
{
};

static_assert(offsetof(VehicleBehavior, mIOwner) == 0x2C);
static_assert(sizeof(VehicleBehavior) == 0x44);

// UTL::Collections::Instanceable<HSIMABLE__*, ISimable>::mList lookup
inline ISimable* FindSimable(void* Handle)
{
	BYTE* List = *(BYTE**)_ISimable_mList;
	DWORD* Node = UTL_Collections_KeyedNode_Search(List, List + 8 * *(int*)_ISimable_mListCount, Handle);
	return Node ? (ISimable*)Node[1] : nullptr;
}

// UTL::Collections::ListableSet<IPlayer>
inline int GetNumPlayers() { return *(int*)_IPlayer_Count; }
inline IPlayer* GetPlayer(int Index) { return (*(IPlayer***)_IPlayer_ListStart)[Index]; }
