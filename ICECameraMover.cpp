#include "stdafx.h"
#include "CameraMover.h"
#include "Settings.h"
#include "ICECameraMover.h"
#include "Camera.h"

// 0x474E82 (ICECameraMover::UpdateFrameEnd): the shake of ICE cameras without a recorded one
void __fastcall ICECameraMover_UpdateShake_Hook(ICECameraMover* Mover, void*, float TimeStep)
{
	hb_ICECameraMover_UpdateShake.fun(Mover, TimeStep);

	ICETake* Take = Mover->mTakePtr;
	if (ICETake_GetValueInt(Take, ICE_SHAKE_TYPE) != 0) return;
	Camera_ApplyNoise(Mover->pCamera, &Mover->mWorldToCamera, Take->pTakeData ? Take->pTakeData->Length * Take->fParameter : 0.0f, CameraShake);
}
