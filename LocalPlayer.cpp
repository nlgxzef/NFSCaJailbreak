#include "stdafx.h"
#include "ScreenPrintf.h"
#include "Settings.h"
#include "GlobalVariables.h"
#include "WidescreenHUD.h"
#include "Interfaces.h"
#include "GRaceStatus.h"
#include "DebugLog.h"
#include "Attrib.h"
#include "CameraMover.h"
#include "WatchCarHUD.h"
#include "CameraAI.h"
#include "PCFNGs.h"
#include "IVehicle.h"
#include "LocalPlayer.h"
#include "DebugVehicleSelection.h"

static const char* GetSimableTypeName(int Type)
{
	switch (Type)
	{
	case SIMABLE_VEHICLE: return "VEHICLE";
	case SIMABLE_SMACKABLE: return "SMACKABLE";
	case SIMABLE_EXPLOSION: return "EXPLOSION";
	case SIMABLE_HUMAN: return "HUMAN";
	case SIMABLE_WEAPON: return "WEAPON";
	case SIMABLE_NEWTON: return "NEWTON";
	case SIMABLE_SENTRY: return "SENTRY";
	case SIMABLE_FRAGMENT: return "FRAGMENT";
	default: return "INVALID";
	}
}

// 0x94C230 (LocalPlayer's Sim::Collision::IListener vtable, OnCollision): the object the player's car hit and its surface.
// The object is the other car's name, the other object's type and attribute collection key, or the world.
void __fastcall LocalPlayer_OnCollision_Hook(void* Listener, void*, BYTE* Info)
{
	hb_LocalPlayer_OnCollision.fun(Listener, Info);
	if (!DoScreenPrintf || !ScreenPrintfVehicleSurface || !Info) return;

	int Type = *(int*)(Info + COLLISIONINFO_FLAGS) & 7;
	ISimable* ObjA = FindSimable(*(void**)(Info + COLLISIONINFO_OBJA));
	ISimable* ObjB = Type == COLLISIONTYPE_OBJECT ? FindSimable(*(void**)(Info + COLLISIONINFO_OBJB)) : nullptr;
	bool OtherIsA = ObjB && ObjB->IsPlayer() && ObjA && !ObjA->IsPlayer();
	ISimable* Other = OtherIsA ? ObjA : ObjB;

	if (Type == COLLISIONTYPE_WORLD) strcpy_s(CollisionObject, "WORLD");
	else if (Type == COLLISIONTYPE_GROUND) strcpy_s(CollisionObject, "GROUND");
	else if (Other)
	{
		IVehicle* Vehicle = (IVehicle*)Other->Find(IVehicle_IHandle);
		const char* VehicleName = Vehicle ? Vehicle->GetVehicleName() : nullptr;
		AttribInstance* Attributes = Other->GetAttributes();
		if (VehicleName) strcpy_s(CollisionObject, VehicleName);
		else sprintf_s(CollisionObject, "%s %08X", GetSimableTypeName(Other->GetSimableType()), Attributes && Attributes->Collection ? Attributes->Collection->mKey : 0);
	}
	else CollisionObject[0] = 0;

	// The other side's surface first
	const AttribCollection* SurfaceA = *(const AttribCollection**)(Info + COLLISIONINFO_OBJA_SURFACE);
	const AttribCollection* SurfaceB = *(const AttribCollection**)(Info + COLLISIONINFO_OBJB_SURFACE);
	const AttribCollection* Collection = OtherIsA ? (SurfaceA ? SurfaceA : SurfaceB) : (SurfaceB ? SurfaceB : SurfaceA);
	AttribInstance Surface(Collection);
	const char* SurfaceName = GetSurfaceName(Surface);
	strcpy_s(CollisionSurface, SurfaceName ? SurfaceName : "");

	static bool Logged = false;
	if (!Logged) DebugLog("ScreenPrintf: first player collision, listener %08X, type %d, %s --- %s", (unsigned)Listener, Type, CollisionObject, CollisionSurface); // Diagnostic
	Logged = true;
}

// IPlayer vtable slot 1
ISimable* __fastcall LocalPlayer_GetSimable_Hook(IPlayer* Player, void*)
{
	if (HUDSimable && Player == GetPlayer(0)) return HUDSimable;
	return ((ISimable*(__thiscall*)(IPlayer*))LOCALPLAYER_GETSIMABLE)(Player);
}
