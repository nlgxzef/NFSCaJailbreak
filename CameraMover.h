#pragma once

#include "InGameFunctions.h"
#include "Camera.h"
#include "Settings.h"

// Camera shake: GVR removed Camera::ApplyNoise (PC: 0x478F90). The camera movers still work out the shake of the road, speed, NOS, brakes,
// police helicopter and ICE cameras every frame, but nothing moves the camera with it. Ported from PC.

#define CM_DEBUG_WORLD 2 // CameraMoverTypes (PS3 symbols)

struct CameraMover // Only the start
{
	void* vtable;
	CameraMover* Next; // bTNode
	CameraMover* Prev;
	int Type;
	int ViewID; // EVIEW_ID
	int Enabled;
	void* pView; // View*
	Camera* pCamera;
};

static_assert(offsetof(CameraMover, pCamera) == 0x1C);

struct ICETakeData // Only the start
{
	ICETakeData* Next; // bTNode
	ICETakeData* Prev;
	void* Group; // ICEGroup*
	float Length;
};

#define ICE_SHAKE_TYPE 48 // ICETake::GetValueInt: 0 = noise, 1 - 5 = recorded shake takes, which GVR kept

#define _WorldTimer ADDR(0xA22284) // Timer, 4000 a second (PC: 0xA99C3C)

inline void(__cdecl* eRotateX)(CameraMatrix* Dest, const CameraMatrix* Src, unsigned short Angle) = (void(__cdecl*)(CameraMatrix*, const CameraMatrix*, unsigned short))ADDR(0x6C4700); // PC: 0x70E2F0
inline void(__cdecl* eRotateY)(CameraMatrix* Dest, const CameraMatrix* Src, unsigned short Angle) = (void(__cdecl*)(CameraMatrix*, const CameraMatrix*, unsigned short))ADDR(0x6C47B0); // PC: 0x70E3A0
inline void(__cdecl* eMulMatrix)(CameraMatrix* Dest, const CameraMatrix* A, const CameraMatrix* B) = (void(__cdecl*)(CameraMatrix*, const CameraMatrix*, const CameraMatrix*))ADDR(0x6C4550);

inline injector::hook_back<void(__thiscall*)(CameraMover* Mover, CameraMatrix* Matrix, float Strength, bool UseWorldTimer)> hb_CameraMover_ChopperNoise;
void __fastcall CameraMover_ChopperNoise_Hook(CameraMover* Mover, void*, CameraMatrix* Matrix, float Strength, bool UseWorldTimer);
inline injector::hook_back<void(__thiscall*)(CameraMover* Mover, CameraMatrix* Matrix, void* Anchor, float TerrainScale, float VelocityScale)> hb_CameraMover_TerrainVelocityNoise;
void __fastcall CameraMover_TerrainVelocityNoise_Hook(CameraMover* Mover, void*, CameraMatrix* Matrix, void* Anchor, float TerrainScale, float VelocityScale);
void CameraShake_Install();

#define CAMERAMOVER_NODE 0x4    // bTNode in CameraMover
