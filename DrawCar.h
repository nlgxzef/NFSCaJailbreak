#pragma once

#include "InGameFunctions.h"
#include "Interfaces.h"
#include "Defines.h"
#include "GManager.h"
#include "GlobalVariables.h"
#include "IVehicle.h"

// PS3 symbols, PC and Arcade offsets (PS3: mVehicle at 0x9C, mVehicleDamage at 0xA8)
struct DrawCar : VehicleBehavior
{
	BYTE DrawVehicle[0x3C]; // IRenderable, IModel, IAttachable, mGeometry, mAttachments, mEffects, mCausality, mCausalityTime
	void* mRenderService; // HSIMSERVICE
	IVehicle* mVehicle;
	void* mSuspension; // ISuspension*
	void* mDamage; // IDamageable*
	void* mVehicleDamage; // IDamageableVehicle*
};

static_assert(offsetof(DrawCar, mVehicle) == 0x84);
static_assert(offsetof(DrawCar, mVehicleDamage) == 0x90);

// PS3 symbols
enum eCarIcon
{
	kCarIcon_None = 0,
	kCarIcon_Target = 1, // Wingman target
	kCarIcon_Blocker = 2,
	kCarIcon_Drafter = 3,
	kCarIcon_Pathfinder = 4,
	kCarIcon_GVRBoss = 9, // GVR: the yellow BOSS icon, set for GVR's boss (ISimable slot 10, PhysicsObject 0x6927D0), 5-8 are GVR's position icons
};

enum eCarIconStatus
{
	kCarIconStatus_Disabled = 0,
	kCarIconStatus_Activated = 1,
	kCarIconStatus_ActivationAllowed = 2,
};

// RenderConn::Pkt_Car_Service, PS3 symbols, same layout on PC and Arcade
struct Pkt_Car_Service
{
	void* vtable; // Sim::Packet
	BYTE Unknown04[0xA8]; // mCompressions to mInGameBreaker
	float mDraftValue;
	BYTE UnknownB0[0x34]; // mDistanceToView to mAnimatedCarShake
	eCarIcon mIcon;
	eCarIconStatus mIconStatus;
	float mIconScale;
};

static_assert(offsetof(Pkt_Car_Service, mDraftValue) == 0xAC);
static_assert(offsetof(Pkt_Car_Service, mIcon) == 0xE4);
static_assert(sizeof(Pkt_Car_Service) == 0xF0);

inline void(__thiscall* DrawCar_OnService)(DrawCar* Car, Pkt_Car_Service* Packet) = (void(__thiscall*)(DrawCar*, Pkt_Car_Service*))ADDR(0x6B9DF0);

inline GManager* GetGManager() { return *(GManager**)_GManager; }

inline injector::hook_back<decltype(DrawCar_OnService)> hb_DrawCar_OnService;
void __fastcall DrawCar_OnService_Hook(DrawCar* Car, void*, Pkt_Car_Service* Packet);
