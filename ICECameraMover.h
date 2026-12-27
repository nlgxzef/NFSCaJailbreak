#pragma once

#include "Camera.h"
#include "CameraMover.h"
#include "ICETake.h"

struct ICECameraMover : CameraMover
{
	char Unknown20[0x7C];
	ICETake* mTakePtr;
	char UnknownA0[0x2830];
	CameraMatrix mWorldToCamera;
};

static_assert(offsetof(ICECameraMover, mTakePtr) == 0x9C);
static_assert(offsetof(ICECameraMover, mWorldToCamera) == 0x28D0);

#define ICECAMERAMOVER_UPDATEFRAMEEND_UPDATESHAKE ADDR(0x474E82)

inline injector::hook_back<void(__thiscall*)(ICECameraMover* Mover, float TimeStep)> hb_ICECameraMover_UpdateShake;
void __fastcall ICECameraMover_UpdateShake_Hook(ICECameraMover* Mover, void*, float TimeStep);
