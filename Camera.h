#pragma once

#include "Settings.h"

typedef float CameraMatrix[4][4]; // bMatrix4

struct CameraParams // PS3 symbols, same layout on PC and Arcade
{
	CameraMatrix Matrix;
	float Position[4];
	float Direction[4];
	float Target[4];
	float NoiseFrequency1[4]; // x, y (position), z, w (rotation)
	float NoiseAmplitude1[4];
	float NoiseFrequency2[4];
	float NoiseAmplitude2[4];
	float FadeColor[4];
	float TargetDistance;
	float FocalDistance;
	float DepthOfField;
	float DOFFalloff;
	float DOFMaxIntensity;
	float NearZ;
	float FarZ;
	float LB_height;
	float SimTimeMultiplier;
	unsigned short FieldOfView; // bAngle
	unsigned short PaddingAngle;
	float PaddingVector2[2];
};

static_assert(offsetof(CameraParams, NoiseFrequency1) == 0x70);
static_assert(offsetof(CameraParams, FieldOfView) == 0xE4);
static_assert(sizeof(CameraParams) == 0xF0);

struct Camera // PS3 symbols, same layout on PC and Arcade
{
	CameraParams CurrentKey;
	CameraParams PreviousKey;
	CameraParams VelocityKey;
	bool bClearVelocity;
	float ElapsedTime;
	int LastUpdateTime;
	int LastDisparateTime;
	int RenderDash;
	float NoiseIntensity;
};

static_assert(offsetof(Camera, NoiseIntensity) == 0x2E4);

inline void(__thiscall* Camera_SetCameraMatrix)(void* Camera, const float* Matrix, float Time) = (void(__thiscall*)(void*, const float*, float))ADDR(0x460550); // bMatrix4 (PC: 0x4822F0)

#define _Camera_StopUpdating ADDR(0x9FC108)       // bool Camera::StopUpdating (PC: 0xA888D8)

#define CAMERA_POSITION_X 0x40              // float, world position
#define CAMERA_NEAR_Z 0xD4                  // float
#define CAMERA_FAR_Z 0xD8                   // float
#define CAMERA_FOV 0xE4                     // unsigned short, bAngle
#define CAMERA_DIRTY_C4 0xC4                // int, cleared when a camera is placed
#define CAMERA_DIRTY_2E0 0x2E0              // int, cleared when a camera is placed

void Camera_ApplyNoise(Camera* Cam, CameraMatrix* Matrix, float Time, float Intensity);

// [Race] HoodCamera: IsPlayerCameraSelectable (0x49A130) "cmp ebp, 1 (POV hood); jnz selectable; xor bl, bl": GVR makes the hood camera unselectable
#define HOODCAMERA_SELECTABLE_CHECK ADDR(0x49A308) // 5 bytes
enum : DWORD { HOODCAMERA_SELECTABLE = ADDR(0x49A30F) };
enum : DWORD { HOODCAMERA_UNSELECTABLE = ADDR(0x49A30D) };
void HoodCamera_SelectableCodeCave();
