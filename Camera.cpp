#include "stdafx.h"
#include "CameraMover.h"
#include "Settings.h"
#include "eViewPlatInfo.h"
#include "Camera.h"
#include "ArcadeCareer.h"

// PC 0x478E00, a random value from -1 to 1 for every whole number, with a straight line between them
static float NoiseOctave(float x)
{
	float Floor = floorf(x);
	float Fraction = x - Floor;
	auto Random = [](unsigned int n)
	{
		n ^= n << 13;
		return 1.0f - ((n * (n * n * 15731 + 789221) + 1376312589) & 0x7FFFFFFF) / 1073741824.0f;
	};
	unsigned int n = (unsigned int)(int)Floor;
	return Random(n) * (1.0f - Fraction) + Random(n + 1) * Fraction;
}

static const float AngleToRadians = 6.2831853f / 65536.0f;

// PC 0x478F30: the same shake on the screen with every field of view, the values are made for 60 degrees
static unsigned short ScaleAngleToFOV(const Camera* Cam, float Degrees)
{
	float Scale = sinf((Cam->CurrentKey.FieldOfView >> 1) * AngleToRadians) / sinf((0x2AAA >> 1) * AngleToRadians);
	float Sine = sinf(Degrees * 6.2831853f / 360.0f) * Scale;
	return (unsigned short)(int)(asinf(min(max(Sine, -1.0f), 1.0f)) / AngleToRadians);
}

// PC 0x478EC0
static float Noise(float x)
{
	float Result = 0.0f, Frequency = 1.0f, Amplitude = 1.0f;
	for (int i = 0; i < 6; i++)
	{
		Result += NoiseOctave(x * Frequency) * Amplitude;
		Frequency *= 2.0f;
		Amplitude *= 0.5f;
	}
	return Result;
}

// Camera::ApplyNoise, port of PC 0x478F90
void Camera_ApplyNoise(Camera* Cam, CameraMatrix* Matrix, float Time, float Intensity)
{
	const CameraParams& Key = Cam->CurrentKey;
	float Offset[4], Total = 0.0f;
	for (int i = 0; i < 4; i++)
	{
		Offset[i] = (Noise(Key.NoiseFrequency1[i] * Time) * Key.NoiseAmplitude1[i] + Noise(Key.NoiseFrequency2[i] * Time) * Key.NoiseAmplitude2[i]) * Intensity;
		Total += Offset[i] * Offset[i];
	}
	Cam->NoiseIntensity = sqrtf(Total);

	alignas(16) CameraMatrix Shake = { { 1, 0, 0, 0 }, { 0, 1, 0, 0 }, { 0, 0, 1, 0 }, { Offset[0], Offset[1], 0, 1 } };
	eRotateX(&Shake, &Shake, ScaleAngleToFOV(Cam, Offset[2]));
	eRotateY(&Shake, &Shake, ScaleAngleToFOV(Cam, Offset[3]));
	eMulMatrix(Matrix, Matrix, &Shake);
}

// HoodCamera 1 keeps GVR's unselectable hood camera in Arcade Career races, 2 makes it selectable everywhere like PC
static bool IsHoodCameraSelectable()
{
	return HoodCamera == PCCAMERA_ALWAYS || (HoodCamera == PCCAMERA_EXCEPT_ARCADECAREER && !ArcadeCareer::IsRaceActive());
}

// 0x49A308, ebp: the POV type
__declspec(naked) void HoodCamera_SelectableCodeCave()
{
	__asm
	{
		cmp ebp, 1
		jne Selectable
		pushad
		call IsHoodCameraSelectable
		test al, al
		popad
		jnz Selectable
		push HOODCAMERA_UNSELECTABLE
		ret
	Selectable:
		push HOODCAMERA_SELECTABLE
		ret
	}
}
