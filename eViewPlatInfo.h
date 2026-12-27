#pragma once

#include "InGameFunctions.h"
#include "eView.h"

// EVIEW_ID (the view name table at 0x9DF880, PC 0xA6B780)
enum EVIEW_ID
{
	EVIEW_FLAILER,
	EVIEW_PLAYER1,
	EVIEW_PLAYER2,
	EVIEW_PLAYER1_RVM,
	EVIEW_PLAYER1_REFLECTION,
	EVIEW_PLAYER2_REFLECTION,
	EVIEW_PLAYER1_GLOW,
	EVIEW_PLAYER2_GLOW,
	EVIEW_PLAYER1_PIP,
	EVIEW_HEADLIGHT_P1,
	EVIEW_HEADLIGHT_P2,
	EVIEW_CUBEMAP_FIRST = 0x16, // The six sides of the car reflection
	EVIEW_CUBEMAP_LAST = 0x1B,
};

inline void(__thiscall* eViewPlatInfo_Update)(void* ViewPlatInfo, eView* View, float NearZ, float FarZ, int Arg4, char Arg5) = (void(__thiscall*)(void*, eView*, float, float, int, char))ADDR(0x6CBFC0); // PC: 0x71B780

extern eView* CurrentProjectionView;
inline injector::hook_back<decltype(eViewPlatInfo_Update)> hb_eViewPlatInfo_Update;
void __fastcall eViewPlatInfo_Update_Hook(void* ViewPlatInfo, void*, eView* View, float NearZ, float FarZ, int Arg4, char Arg5);

// 0x6CC174, 0x6CC1AA (eViewPlatInfo::Update, UpdateProjMatrix)
// The game keeps the horizontal FOV and narrows the vertical one on wider screens (Vert-): vertical angle = horizontal angle * H/W (/ 0.8696 for the player views).
// It scales the angle instead of its tangent, so the image is a bit stretched horizontally.
// FixFOV: keep the vertical FOV the game has on 4:3 and get the horizontal one from the aspect ratio (Hor+), 4:3 looks the same as without it.
// FOVScaling: keep the game's stretch (from 4:3 with FixFOV), or get the horizontal FOV from the vertical one and the aspect ratio (pixel perfect).
#define _PlayerViewVerticalFOVScale ADDR(0x9D7E60) // float, 0.8696

inline injector::hook_back<decltype(UpdateProjMatrix)> hb_UpdateProjMatrix;
void __stdcall UpdateProjMatrix_Hook(float* Matrix, float ProjW, float ProjH, float NearZ, float FarZ);

inline void(__cdecl* eCreateLookAtMatrix)(float* Matrix, const float* Eye, const float* Target, const float* Up) = (void(__cdecl*)(float*, const float*, const float*, const float*))ADDR(0x6CBC60); // bMatrix4, bVector3 (PC: 0x71B430)

#define _VehicleRenderConnTable ADDR(0xB40BB4)    // VehicleRenderConn**, UTL::Collections::Listable<VehicleRenderConn, 10>::mTable (PC: 0xB77DB4)
#define _VehicleRenderConnCount ADDR(0xB40BBC)    // int (PC: 0xB77DBC)
#define _Player1HeadlightView ADDR(0xB11460)      // eView, EVIEW_HEADLIGHT_P1 (PC: 0xB4B390)
#define _Player2HeadlightView ADDR(0xB114E0)      // eView, EVIEW_HEADLIGHT_P2 (PC: 0xB4B410)

#define CARRENDERUSAGE_PLAYER 0
#define CARRENDERUSAGE_AI_RACER 2

#define EFFECTPARAM_HEADLIGHT1_COLOUR 0x2F  // cvHeadlight1Colour (PC and arcade ShaderLib::Init)
#define EFFECTPARAM_HEADLIGHT2_COLOUR 0x30  // cvHeadlight2Colour
#define ID3DXEFFECT_SETVECTOR 34            // vtable slot

void eUpdateHeadlightViews();

extern float HeadlightColours[2][4];
