#pragma once

#include "stdafx.h"
#include "InGameFunctions.h"
#include "eViewPlatInfo.h"
#include "CarRenderInfo.h"
#include "Defines.h"
#include "Settings.h"
#include "eView.h"

// --- Depth of field ([Display] DepthOfField) ---
// The final render's "visualtreatment_enchanced" technique blurs each pixel by its distance from the camera's focus, read from DEPTHBUFFER_TEXTURE.
// PS3 gives it the frame's depth buffer. PC and GVR give it a 1x1 white texture (0xB0B450), so every pixel is at the far plane and the whole picture gets the background's blur.
// The game has a real depth texture: the motion blur pass (0x6DB91D) draws the world's z/w into render target 7, and adds the cars (0x6D8470) when depth of field is on, but nothing reads it for depth of field.
// GVR also turns motion blur on only with NOS, so the texture is usually not drawn. Here it's made with or without motion blur, drawn whenever depth of field is on, and given to the shader.
#define DEPTHOFFIELD_CREATE_DEPTHTEXTURE_CALL ADDR(0x6CBC17) // sub_6CBBF0 (render target setup, also after eResetDevice): call sub_6CB470, only with motion blur on
#define DEPTHOFFIELD_PREPARE_FRAME_CALL ADDR(0x6DB918) // sub_6DB6E0: call sub_6CD430 (render states), right before the depth pass
#define DEPTHOFFIELD_DEPTHPASS_FLAG ADDR(0x6DB91F) // cmp g_MotionBlurEnable, ebx: the variable's address
#define DEPTHOFFIELD_MOTIONBLUR_CALL ADDR(0x6DB294) // ePostCullRenderFrame: call sub_6D5820 (motion blur)
#define DEPTHOFFIELD_CARDEPTH_CALL ADDR(0x6DB39D) // ePostCullRenderFrame: call sub_6D8470 (cars into the depth texture), while racing
#define DEPTHOFFIELD_CARDEPTH_MOTIONBLUR_CHECK ADDR(0x6D847C) // sub_6D8470: jz, skips it without motion blur
#define DEPTHOFFIELD_CARDEPTH_RENDERCARS_CALL ADDR(0x6D84FC) // sub_6D8470: call sub_757940 (the racing cars)
#define DEPTHOFFIELD_FRONTENDCARS_CALL ADDR(0x6DB3A7) // ePostCullRenderFrame: call sub_76BD40 (the front end's cars)
#define DEPTHOFFIELD_DEPTHTEXTURE ADDR(0x6D604F) // sub_6D5EE0 (final render): mov edx, dword_B0B450: the variable's address
#define DEPTHOFFIELD_PARTICLES_DEPTHTEXTURE ADDR(0x6D5492) // sub_6D5490 (soft particles): cmp dword_A78E68, 0: the variable's address
#define DEPTHOFFIELD_FLARES_DEPTHTEXTURE ADDR(0x6F0A58) // XFlareManager::DrawBatch: same
#define DEPTHOFFIELD_SETPARAMETERS_CALL ADDR(0x6D6165) // sub_6D5EE0: call sub_6CE190 (PS3's DepthOfField::SetParameters)

// --- Pause screen background blur ([Display] PauseBlur) ---
// FEManager::Update sets IVisualTreatment::BlurAmount to 1 each frame while the game is paused (not in photo mode), and eRenderFrame_Main resets it. PS3, PC and GVR all do it.
// PC's final render (0x726C56) then uses the white depth texture so everything counts as far away, but its blur texture, technique and parameters all still need a camera with depth of field, so it never shows.
// GVR doesn't read BlurAmount at all. Here it's enough by itself: full blur on the whole scene, before the front end is drawn.
#define PAUSEBLUR_BLURTEXTURE_ISACTIVE_CALL ADDR(0x6CE0FA) // sub_6CE0F0 (makes the blurred picture): call sub_6C7F50
#define PAUSEBLUR_FINALRENDER_ISACTIVE_CALL ADDR(0x6D5FB6) // sub_6D5EE0 (final render, picks "visualtreatment_enchanced"): call sub_6C7F50
// --- Motion blur ([Display] MotionBlur) ---
// GVR turns the Motion Blur option off after making the render targets (so the saved option is lost), off again whenever the player doesn't use NOS, and off after a scene (0x9D816C, read by 0x6C80B0).
#define MOTIONBLUR_SETUP_OFF ADDR(0x6CBC40)       // sub_6CBBF0: mov byte_9D816C, 0 (7 bytes); mov g_MotionBlurEnable, 0 (10 bytes)
#define MOTIONBLUR_NO_NOS ADDR(0x425FE9)          // AIVehicleHuman::FetchInput: mov byte_9D816C, al (5 bytes); mov g_MotionBlurEnable, ebx (6 bytes)
#define MOTIONBLUR_NOS ADDR(0x426377)             // AIVehicleHuman::FetchInput: mov byte_9D816C, 1 (7 bytes); mov g_MotionBlurEnable, 1 (10 bytes)
#define MOTIONBLUR_NIS_RELEASE ADDR(0x70B45A)     // NISActivity::Release: mov byte_9D816C, 0: the value
#define _MotionBlurScale ADDR(0x9D8138)           // float 0.01 (PC: same value): sub_6C80B0's speed blur offset scale, the length of the motion blur

#define _pVisualTreatmentPlat ADDR(0xA79110)      // IVisualTreatment*

#define _Player1View ADDR(0xB11060)               // eView, EVIEW_PLAYER1
#define _SceneDepthTexture ADDR(0xA78E68)         // IDirect3DTexture9*, A16B16G16R16F, z/w (render target 7)
#define _WhiteDepthTexture ADDR(0xB0B450)         // IDirect3DTexture9*, 1x1 white
#define _SceneDepthRenderTarget ADDR(0xA78AE4)    // Render target 7
#define _RenderCameras ADDR(0xB11F30)             // RenderCamera per EVIEW_ID
#define _FrontEndRenderingCarList ADDR(0xB40740)  // bTList<FrontEndRenderingCar>
#define _GameFlowState ADDR(0xA2273C)             // int
#define GAMEFLOW_STATE_RACING 6

#define EFFECTPARAM_DEPTHOFFIELD_ENABLED 0x0D // cbDepthOfFieldEnabled (ShaderLib::Init)
#define EFFECTPARAM_DRAW_DEPTHOFFIELD 0x0E  // cbDrawDepthOfField, tints the blurred parts (debug)
#define EFFECTPARAM_DEPTHOFFIELD_PARAMS 0x2C // cvDepthOfFieldParams
#define EFFECTPARAM_MISCMAP6 0x5E           // MISCMAP6_TEXTURE, the blurred picture
#define ID3DXEFFECT_SETBOOL 26              // vtable slots
#define ID3DXEFFECT_SETTEXTURE 52

#define DEPTHOFFIELD_NEARZ 0.5f             // The near plane the parameters are made for (focus * 2 in PS3 and GVR): the shader works in z / near
#define DEPTHOFFIELD_MIN_FALLOFF 0.2f
#define DEPTHOFFIELD_PS3_FALLOFF_SCALE 0.45f // PS3's DOF_FALLOFF_SCALE, GVR doesn't have it
#define DEPTHOFFIELD_GVR_FALLOFF_SCALE 1.0f // [Display] DepthOfFieldFalloffScale's default

// The renderer's copy of a view's camera, filled from the Camera each frame (0x6F0690); the names after PS3's CameraParams
struct RenderCamera
{
	int pad0;
	bool HasCamera;
	char pad5[0x9B];
	float FocalDistance;
	float DepthOfField;
	float DOFFalloff;
	float DOFMaxIntensity;
	char padB0[0x130];
};
static_assert(offsetof(RenderCamera, FocalDistance) == 0xA0);
static_assert(sizeof(RenderCamera) == 0x1E0);

// PS3 symbols
struct IVisualTreatment
{
	char pad0[0x90];
	float BlurAmount;
};
static_assert(offsetof(IVisualTreatment, BlurAmount) == 0x90);

// PS3 symbols, the arcade's has 0x20 more before RenderInfo
struct FrontEndRenderingCar
{
	FrontEndRenderingCar* Next;
	FrontEndRenderingCar* Prev;
	char pad8[0xC10];
	struct CarRenderInfo* RenderInfo;
	int ViewID;
	float Position[4];
	float BodyMatrix[4][4];
};
static_assert(offsetof(FrontEndRenderingCar, RenderInfo) == 0xC18);
static_assert(offsetof(FrontEndRenderingCar, BodyMatrix) == 0xC30);

inline bool(__thiscall* DepthOfField_IsActive)(void* DepthOfField, int ViewID) = (bool(__thiscall*)(void*, int))ADDR(0x6C7F50); // Doesn't use the first argument
inline void(__cdecl* eSetRenderTarget)(void* RenderTarget, bool Clear, unsigned int ClearColour) = (void(__cdecl*)(void*, bool, unsigned int))ADDR(0x6C41F0);
inline void(__cdecl* RenderCarsIntoDepthTexture)(eView* View) = (void(__cdecl*)(eView*))ADDR(0x6D8470);

inline injector::hook_back<void(__cdecl*)()> hb_DepthOfField_CreateDepthTexture;
void DepthOfField_CreateDepthTexture_Hook();
inline injector::hook_back<void(__cdecl*)()> hb_DepthOfField_PrepareFrame;
void DepthOfField_PrepareFrame_Hook();
inline injector::hook_back<void(__thiscall*)(void* VisualTreatment, int ViewID)> hb_DepthOfField_MotionBlur;
void __fastcall DepthOfField_MotionBlur_Hook(void* VisualTreatment, void*, int ViewID);
void __cdecl DepthOfField_CarDepth_Hook(eView* View);
inline injector::hook_back<void(__cdecl*)(eView* View, int Reflection)> hb_DepthOfField_RenderCars;
void __cdecl DepthOfField_RenderCars_Hook(eView* View, int Reflection);
inline injector::hook_back<void(__cdecl*)(eView* View, int Reflection)> hb_DepthOfField_FrontEndCars;
void __cdecl DepthOfField_FrontEndCars_Hook(eView* View, int Reflection);
bool __fastcall PauseBlur_IsActive_Hook(void* DepthOfFieldTexture, void*, int ViewID);
inline injector::hook_back<void(__thiscall*)(void** DepthOfField, int ViewID, BYTE* Effect)> hb_DepthOfField_SetParameters;
void __fastcall DepthOfField_SetParameters_Hook(void** DepthOfField, void*, int ViewID, BYTE* Effect);

void DepthOfField_Install();
