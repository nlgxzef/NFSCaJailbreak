#include "stdafx.h"
#include "CameraMover.h"
#include "Settings.h"
#include "CubicCameraMover.h"
#include "Camera.h"
#include "ICECameraMover.h"





static float GetWorldTime()
{
	return *(int*)_WorldTimer * 0.00025f;
}

// 0x46ED3D (CubicCameraMover::Update)
void __fastcall CameraMover_ChopperNoise_Hook(CameraMover* Mover, void*, CameraMatrix* Matrix, float Strength, bool UseWorldTimer)
{
	// Only a helicopter near the camera sets the noise, its frequency is never negative
	float& Frequency = Mover->pCamera->CurrentKey.NoiseFrequency1[0];
	float OldFrequency = Frequency;
	Frequency = -1.0f;

	hb_CameraMover_ChopperNoise.fun(Mover, Matrix, Strength, UseWorldTimer);

	if (Frequency == -1.0f) Frequency = OldFrequency;
	else Camera_ApplyNoise(Mover->pCamera, Matrix, GetWorldTime(), CameraShake);
}

// 0x46ED6C (CubicCameraMover::Update)
void __fastcall CameraMover_TerrainVelocityNoise_Hook(CameraMover* Mover, void*, CameraMatrix* Matrix, void* Anchor, float TerrainScale, float VelocityScale)
{
	hb_CameraMover_TerrainVelocityNoise.fun(Mover, Matrix, Anchor, TerrainScale, VelocityScale);
	if (Anchor) Camera_ApplyNoise(Mover->pCamera, Matrix, GetWorldTime(), CameraShake);
}

void CameraShake_Install()
{
	hb_CameraMover_ChopperNoise.fun = injector::MakeCALL(CUBICCAMERAMOVER_UPDATE_CHOPPERNOISE, CameraMover_ChopperNoise_Hook, true).get();
	hb_CameraMover_TerrainVelocityNoise.fun = injector::MakeCALL(CUBICCAMERAMOVER_UPDATE_TERRAINVELOCITYNOISE, CameraMover_TerrainVelocityNoise_Hook, true).get();
	hb_ICECameraMover_UpdateShake.fun = injector::MakeCALL(ICECAMERAMOVER_UPDATEFRAMEEND_UPDATESHAKE, ICECameraMover_UpdateShake_Hook, true).get();
}
