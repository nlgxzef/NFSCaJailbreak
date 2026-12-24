#include "stdafx.h"
#include "DepthOfField.h"
#include "DebugLog.h"
#include "Settings.h"
#include "FEOptionsStateManager.h"
#include "Camera.h"
#include "eEffect.h"

static int DepthPassWanted = 0; // Takes g_MotionBlurEnable's place in front of the depth pass
static void* DepthTexture = nullptr; // Takes the 1x1 white texture's place
static void* ParticleDepthTexture = nullptr; // The depth texture for soft particles and light flares, only with motion blur like the game
static bool HasMotionBlur = false; // Motion blur was on when the render targets were made: without its texture the game skipped it

static bool IsDepthOfFieldOn(int ViewID)
{
	return DepthOfField != DEPTHOFFIELD_OFF && *(void**)_SceneDepthTexture && DepthOfField_IsActive(nullptr, ViewID);
}

static bool IsPauseBlurOn()
{
	IVisualTreatment* VisualTreatment = *(IVisualTreatment**)_pVisualTreatmentPlat;
	return PauseBlur != PAUSEBLUR_OFF && VisualTreatment && VisualTreatment->BlurAmount > 0.0f && !IsTimeOfDayPreviewOn(); // TimeOfDayPreview shows the world while the slider moves
}

// 0x6CE0FA, 0x6D5FB6
bool __fastcall PauseBlur_IsActive_Hook(void* DepthOfFieldTexture, void*, int ViewID)
{
	return IsPauseBlurOn() || DepthOfField_IsActive(DepthOfFieldTexture, ViewID);
}

// 0x6CBC17
void DepthOfField_CreateDepthTexture_Hook()
{
	int* MotionBlurEnable = (int*)_g_MotionBlurEnable;
	int OldEnable = *MotionBlurEnable;
	HasMotionBlur = OldEnable != 0;
	*MotionBlurEnable = 1;
	hb_DepthOfField_CreateDepthTexture.fun();
	*MotionBlurEnable = OldEnable;
}

// 0x6DB918
void DepthOfField_PrepareFrame_Hook()
{
	hb_DepthOfField_PrepareFrame.fun();

	void* SceneDepth = *(void**)_SceneDepthTexture;
	if (MotionBlur != MOTIONBLUR_GVR) HasMotionBlur = SceneDepth && *(int*)_g_MotionBlurEnable; // The option can change at any time
	DepthTexture = SceneDepth && !IsPauseBlurOn() ? SceneDepth : *(void**)_WhiteDepthTexture;
	ParticleDepthTexture = HasMotionBlur ? SceneDepth : nullptr;

	bool IsOn = IsDepthOfFieldOn(EVIEW_PLAYER1);
	DepthPassWanted = IsOn || (HasMotionBlur && *(int*)_g_MotionBlurEnable);
	// Soft particles read it all the time: don't leave them an old frame's depth
	if (SceneDepth && !DepthPassWanted) eSetRenderTarget((void*)_SceneDepthRenderTarget, true, 0xFFFFFFFF);

	static bool WasOn = false;
	if (IsOn != WasOn)
	{
		WasOn = IsOn;
		RenderCamera* Camera = (RenderCamera*)_RenderCameras + EVIEW_PLAYER1;
		if (IsOn) DebugLog("DepthOfField: on, focus %g, depth %g, falloff %g, intensity %g, state %d", Camera->FocalDistance, Camera->DepthOfField, Camera->DOFFalloff, Camera->DOFMaxIntensity, *(int*)_GameFlowState);
		else DebugLog("DepthOfField: off");
	}
}

// 0x6DB294
void __fastcall DepthOfField_MotionBlur_Hook(void* VisualTreatment, void*, int ViewID)
{
	if (HasMotionBlur) hb_DepthOfField_MotionBlur.fun(VisualTreatment, ViewID);
}

// 0x6DB39D
void __cdecl DepthOfField_CarDepth_Hook(eView* View)
{
	if (IsDepthOfFieldOn(EVIEW_PLAYER1)) RenderCarsIntoDepthTexture(View);
}

// 0x6D84FC
void __cdecl DepthOfField_RenderCars_Hook(eView* View, int Reflection)
{
	if (*(int*)_GameFlowState == GAMEFLOW_STATE_RACING) hb_DepthOfField_RenderCars.fun(View, Reflection);
	else hb_DepthOfField_FrontEndCars.fun(View, Reflection);
}

// 0x6DB3A7: the game only draws racing cars into the depth texture, so the garage's car would be blurred with what's behind it
void __cdecl DepthOfField_FrontEndCars_Hook(eView* View, int Reflection)
{
	if (!IsDepthOfFieldOn(EVIEW_PLAYER1))
	{
		hb_DepthOfField_FrontEndCars.fun(View, Reflection);
		return;
	}

	// Each call lowers the cars' body matrices after drawing: draw the depth with the same ones
	struct { FrontEndRenderingCar* Car; float Position[4]; } Cars[16];
	int NumCars = 0;
	FrontEndRenderingCar* Head = (FrontEndRenderingCar*)_FrontEndRenderingCarList;
	for (FrontEndRenderingCar* Car = Head->Next; Car != Head && NumCars < 16; Car = Car->Next)
	{
		Cars[NumCars].Car = Car;
		memcpy(Cars[NumCars++].Position, Car->BodyMatrix[3], sizeof(Cars[0].Position));
	}

	hb_DepthOfField_FrontEndCars.fun(View, Reflection);
	for (int i = 0; i < NumCars; i++) memcpy(Cars[i].Car->BodyMatrix[3], Cars[i].Position, sizeof(Cars[i].Position));
	RenderCarsIntoDepthTexture(View);
}

// 0x6D6165: PS3's DepthOfField::SetParameters
void __fastcall DepthOfField_SetParameters_Hook(void** DepthOfFieldTexture, void*, int ViewID, BYTE* Effect)
{
	bool IsPauseBlur = IsPauseBlurOn();
	if (!IsPauseBlur && DepthOfField == DEPTHOFFIELD_GVR)
	{
		hb_DepthOfField_SetParameters.fun(DepthOfFieldTexture, ViewID, Effect);
		return;
	}

	void* D3DXEffect = *(void**)(Effect + EEFFECT_D3DX_EFFECT);
	void** VTable = *(void***)D3DXEffect;
	auto SetBool = (HRESULT(__stdcall*)(void*, void*, BOOL))VTable[ID3DXEFFECT_SETBOOL];
	auto SetVector = (HRESULT(__stdcall*)(void*, void*, const float*))VTable[ID3DXEFFECT_SETVECTOR];
	auto SetTexture = (HRESULT(__stdcall*)(void*, void*, void*))VTable[ID3DXEFFECT_SETTEXTURE];
	auto GetParam = [Effect](int Param) { return *(void**)(Effect + EEFFECT_PARAMS + Param * EEFFECT_PARAM_SIZE); };

	bool IsOn = IsDepthOfFieldOn(ViewID);
	if (IsPauseBlur)
	{
		// The depth texture is white: in focus nowhere. An intensity over 1 uses the blurred picture's smaller mip
		IVisualTreatment* VisualTreatment = *(IVisualTreatment**)_pVisualTreatmentPlat;
		float Params[4] = { 0.0f, 0.0f, 1.0f, VisualTreatment->BlurAmount * PauseBlurStrength };
		SetVector(D3DXEffect, GetParam(EFFECTPARAM_DEPTHOFFIELD_PARAMS), Params);
		SetTexture(D3DXEffect, GetParam(EFFECTPARAM_MISCMAP6), *DepthOfFieldTexture);
	}
	else if (IsOn)
	{
		RenderCamera* Camera = (RenderCamera*)_RenderCameras + ViewID;

		// The shader compares z / near, the focus values are in meters
		float NearZ = DEPTHOFFIELD_NEARZ;
		BYTE* ViewCamera = *(BYTE**)(_Player1View + EVIEW_CAMERA);
		if (ViewCamera && *(float*)(ViewCamera + CAMERA_NEAR_Z) > 0.0f) NearZ = *(float*)(ViewCamera + CAMERA_NEAR_Z);

		float Falloff = max(Camera->DOFFalloff, DEPTHOFFIELD_MIN_FALLOFF);
		Falloff *= DepthOfFieldFalloffScale;

		float Params[4] = { Camera->FocalDistance / NearZ, Camera->DepthOfField * DEPTHOFFIELD_NEARZ / NearZ, Falloff, Camera->DOFMaxIntensity };
		SetVector(D3DXEffect, GetParam(EFFECTPARAM_DEPTHOFFIELD_PARAMS), Params);
		SetTexture(D3DXEffect, GetParam(EFFECTPARAM_MISCMAP6), *DepthOfFieldTexture);
	}
	SetBool(D3DXEffect, GetParam(EFFECTPARAM_DEPTHOFFIELD_ENABLED), IsPauseBlur || IsOn);
	SetBool(D3DXEffect, GetParam(EFFECTPARAM_DRAW_DEPTHOFFIELD), FALSE);
}

void DepthOfField_Install()
{
	if (MotionBlur != MOTIONBLUR_GVR)
	{
		injector::MakeNOP(MOTIONBLUR_SETUP_OFF, 17, true);
		injector::MakeNOP(MOTIONBLUR_NO_NOS, 11, true);
		injector::MakeNOP(MOTIONBLUR_NOS, 17, true);
		injector::WriteMemory<BYTE>(MOTIONBLUR_NIS_RELEASE, 1, true);
	}
	if (MotionBlurStrength != 1.0f) injector::WriteMemory<float>(_MotionBlurScale, *(float*)_MotionBlurScale * MotionBlurStrength, true);
	if (PauseBlur != PAUSEBLUR_OFF)
	{
		injector::MakeCALL(PAUSEBLUR_BLURTEXTURE_ISACTIVE_CALL, PauseBlur_IsActive_Hook, true);
		injector::MakeCALL(PAUSEBLUR_FINALRENDER_ISACTIVE_CALL, PauseBlur_IsActive_Hook, true);
	}
	if (PauseBlur != PAUSEBLUR_OFF || DepthOfField != DEPTHOFFIELD_GVR) hb_DepthOfField_SetParameters.fun = injector::MakeCALL(DEPTHOFFIELD_SETPARAMETERS_CALL, DepthOfField_SetParameters_Hook, true).get();
	if (DepthOfField == DEPTHOFFIELD_GVR || DepthOfField == DEPTHOFFIELD_OFF) return;

	hb_DepthOfField_CreateDepthTexture.fun = injector::MakeCALL(DEPTHOFFIELD_CREATE_DEPTHTEXTURE_CALL, DepthOfField_CreateDepthTexture_Hook, true).get();
	hb_DepthOfField_PrepareFrame.fun = injector::MakeCALL(DEPTHOFFIELD_PREPARE_FRAME_CALL, DepthOfField_PrepareFrame_Hook, true).get();
	injector::WriteMemory<int*>(DEPTHOFFIELD_DEPTHPASS_FLAG, &DepthPassWanted, true);
	hb_DepthOfField_MotionBlur.fun = injector::MakeCALL(DEPTHOFFIELD_MOTIONBLUR_CALL, DepthOfField_MotionBlur_Hook, true).get();
	injector::MakeCALL(DEPTHOFFIELD_CARDEPTH_CALL, DepthOfField_CarDepth_Hook, true);
	injector::MakeNOP(DEPTHOFFIELD_CARDEPTH_MOTIONBLUR_CHECK, 6, true);
	hb_DepthOfField_RenderCars.fun = injector::MakeCALL(DEPTHOFFIELD_CARDEPTH_RENDERCARS_CALL, DepthOfField_RenderCars_Hook, true).get();
	hb_DepthOfField_FrontEndCars.fun = injector::MakeCALL(DEPTHOFFIELD_FRONTENDCARS_CALL, DepthOfField_FrontEndCars_Hook, true).get();
	injector::WriteMemory<void**>(DEPTHOFFIELD_DEPTHTEXTURE, &DepthTexture, true);
	injector::WriteMemory<void**>(DEPTHOFFIELD_PARTICLES_DEPTHTEXTURE, &ParticleDepthTexture, true);
	injector::WriteMemory<void**>(DEPTHOFFIELD_FLARES_DEPTHTEXTURE, &ParticleDepthTexture, true);
}
