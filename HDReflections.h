#pragma once

#include "InGameFunctions.h"
#include "eViewPlatInfo.h"
#include "Defines.h"
#include "eView.h"

// --- HD Reflections ([HDReflections]) ---
// The features of Aero_'s NFSC HD Reflections (https://github.com/AeroWidescreen/NFSHDReflections, GPLv3), used with permission.
// Already in Jailbreak and not repeated here: pause blur ([Display] PauseBlur), mirror and PiP textures (RvmPip.cpp).

// Resolutions: the render targets are made by sub_6CBBF0, at boot and after each device reset
#define HDREFLECTIONS_CUBEMAP_CALL ADDR(0x6CBC12)         // call sub_6C42C0 (car reflection cubemap)
#define HDREFLECTIONS_CUBEMAP_SIZE ADDR(0x6C4301)         // sub_6C42C0: and eax, 0F0h; add eax, 10h. The size is the value + 16 (16 without car reflections)
#define HDREFLECTIONS_ROAD_WIDTH_CALL ADDR(0x6CB2CC)      // sub_6CB2B0 (road reflection texture): call sub_6C40D0 (largest power of two) for the width
#define HDREFLECTIONS_ROAD_HEIGHT_CALL ADDR(0x6CB2EB)     // and the height
#define HDREFLECTIONS_ROAD_VIEWPORT_WIDTH_1 ADDR(0x6CD363) // sub_6CD210 (view sizes): mov [ecx+14h], 320
#define HDREFLECTIONS_ROAD_VIEWPORT_WIDTH_2 ADDR(0x6CD39A)
#define HDREFLECTIONS_ROAD_VIEWPORT_HEIGHT_1 ADDR(0x6CD36A) // mov [ecx+18h], 240
#define HDREFLECTIONS_ROAD_VIEWPORT_HEIGHT_2 ADDR(0x6CD3A1)
#define _CarCubemapAvailable ADDR(0x9D7FDF)               // bool, cleared with the two options below when the cubemap can't be created
#define _g_CarEnvironmentMapUpdateRate ADDR(0x9D9508)     // int
#define HDREFLECTIONS_CUBEMAP_FALLBACK_SIZE 256     // The game's size

// Front end cubemap: PC makes the texture in the same function (0x70DE00). GVR doesn't, but still loads the pictures for it (GLOBAL\DYNTEX.BIN)
#define HDREFLECTIONS_FECUBEMAP_CALLBACK ADDR(0x6C5CC9)   // sub_6C5C70 (garage load): push offset sub_6C5B90, called once for each picture
#define _FEEnvMapFormat ADDR(0x9D7C3C)                    // D3DFORMAT, DXT1
#define _FEEnvMapFaceNames ADDR(0x9D7F50)                 // const char*[6]: XPOS, XNEG, YPOS, YNEG, ZPOS, ZNEG
#define _FEEnvMapFacesLoaded ADDR(0xA78C88)               // unsigned char
#define HDREFLECTIONS_MAIN_GARAGE "QRACE"           // GARAGETYPE_MAIN_FE's prefix: its X and Z pictures are swapped

// Scenery detail: each view gets an entry with flags that pick the models
struct SceneryCullEntry
{
	eView* View;
	unsigned int Flags;
};
#define SCENERYCULL_MAIN_VIEW 0x8002                // What the player's view has
#define SCENERYCULL_MIRROR 0x40
#define SCENERYCULL_CUBEMAP 0x8002180
#define SCENERYCULL_LOW_DETAIL 0x2000
#define HDREFLECTIONS_LOW_DETAIL_TEST ADDR(0x735AC8)      // sub_7359D0: test ch, 30h. 20h is SCENERYCULL_LOW_DETAIL, only the mirror and the cubemap have it
inline const GameAddress GrandSceneryCullInfo_AddView_Calls[] = { 0x6C618C, 0x6C61CB, 0x6C621E, 0x6C6235 }; // sub_6C6120 (every frame, for each view)

// Views and passes
#define _RoadReflectionView ADDR(0xB111E0)                // eView, EVIEW_PLAYER1_REFLECTION
#define _MirrorView ADDR(0xB11160)                        // eView, EVIEW_PLAYER1_RVM
#define _CurrentRenderTarget ADDR(0xA78E54)               // RenderTargetEntry*
#define _RenderPass ADDR(0x9D939C)                        // int, 3 while the reflections draw their models, 2 after
#define _g_EmitterSystem ADDR(0xB11DF0)                   // EmitterSystem
#define HDREFLECTIONS_FRAME_CALL ADDR(0x6DB7E7)           // sub_6DB6E0: call sub_6C6120, every frame before the reflections
#define HDREFLECTIONS_ROAD_SCENERY_FLUSH_CALL ADDR(0x6DACFB) // sub_6DAC60 (road reflection): after its scenery, with detailed road reflections on a wet road
#define HDREFLECTIONS_ROAD_FLAREPOOL_CALL ADDR(0x6DAD4D)  // sub_6DAC60: call eRenderLightFlarePool
#define HDREFLECTIONS_ROAD_VEHICLEFLARES_CALL ADDR(0x6DAE34) // sub_6DAC60: call RenderVehicleFlares, after the blur
#define HDREFLECTIONS_CAR_HEADLIGHTS_CALL ADDR(0x756B77)  // CarRenderInfo::RenderFlaresOnCar: call RenderTextureHeadlights
#define HDREFLECTIONS_CAR_FLARE_CALL ADDR(0x75742B)       // CarRenderInfo::RenderFlaresOnCar: call eRenderLightFlare
#define HDREFLECTIONS_FLARE_CALL_1 ADDR(0x6F3D10)         // sub_6F3C30: call eRenderLightFlare
#define HDREFLECTIONS_FLARE_CALL_2 ADDR(0x6F5B40)         // eRenderLightFlarePool: call eRenderLightFlare
#define HDREFLECTIONS_MIRROR_DRAWBATCH_CALL ADDR(0x6DAFAE) // sub_6DAEB0 (mirror): call XFlareManager::DrawBatch, its last step
#define HDREFLECTIONS_XENON_EMITTERS_CALL ADDR(0x6FE8F4)  // EmitterSystem::Render: call sub_6F9010

// The start of the render target table's entries (sub_6CB560)
struct RenderTargetEntry
{
	int Index;
	int ViewID; // EVIEW_ID
};

// Reflection shader and brightness
#define _ShaderEffects ADDR(0xAE7B80)                     // eEffect*[] by effect ID
#define EFFECT_ID 0x4                               // int, in eEffect
#define EFFECT_ID_WORLDREFLECT 1
#define EFFECT_ID_WORLDNORMALMAP 3
#define _CarEffect ADDR(0xB0B4E8)                         // eEffect*
#define EFFECT_LOW_TECHNIQUE 0x1774                 // int, in eEffect
#define EFFECT_LOW_TECHNIQUE_ON 2
#define HDREFLECTIONS_ADDMODEL_CALL ADDR(0x6D8208)        // eViewPlatInterface::Render: call sub_6D6A30 (adds a mesh to the draw list)
#define HDREFLECTIONS_BRIGHTNESS_WORLD_CALL ADDR(0x6EF82D) // SetVectorFA(cvVertexPowerBrightness) of the world effects
#define HDREFLECTIONS_BRIGHTNESS_NORMALMAP_CALL ADDR(0x6F0573)
#define HDREFLECTIONS_BRIGHTNESS_SKY_CALL ADDR(0x6F0642)

// Alignment and size of the car reflection
#define _EnvMapPullAmount ADDR(0x9E0328)                  // float, 0.4: moves the reflection to hide that its sides don't line up
#define ENVMAP_PULL_ALIGNED 0.0f
#define ENVMAP_PULL_ALIGNMENT_ONLY 0.6f
#define ENVMAP_PULL_ASPECT_ONLY -0.5f
#define _SkyRoadScale ADDR(0x94FFB0)                      // float, 0.06, only for the road reflection
#define HDREFLECTIONS_SKY_CUBEMAP_SCALE ADDR(0x73F560)    // fld flt_94FFAC (0.02)
#define HDREFLECTIONS_SKY_ROAD_SCALE 0.5f
#define HDREFLECTIONS_CUBEMAP_INDEX ADDR(0x6EF861)        // mov eax, cubeIndex: which of the last cubemaps the cars show
#define HDREFLECTIONS_MIRROR_DEFAULT ADDR(0x493AA1)       // DALOptions::GetDefaultInt(DAL_OPTIONS_REARVIEW_ON): mov [edx], 0

// Light flares
#define HDREFLECTIONS_FLARESIZE_CUBEMAP ADDR(0x6F5ADB)    // eRenderLightFlarePool: jle, reflections get their own flare size
#define HDREFLECTIONS_FLARESIZE_MIRROR ADDR(0x6F5AD1)     // jz
#define HDREFLECTIONS_FLARE_AXIS_CALL ADDR(0x6F3955)      // eRenderLightFlare: scales the flare's Y axis
#define _FlareRotation ADDR(0x9E0194)                     // float, 240.0
#define _FlareDefinitions ADDR(0x9E0088)                  // { FlareDefinition*, int }[] by flare type
#define LIGHTFLARE_TYPE 0x2C                        // unsigned char, in eLightFlare
#define FLARE_TYPE_COP_BLUE 5
#define FLARE_TYPE_COP_RED 6
#define HDREFLECTIONS_CUBEMAP_FLARE_H 180.0f        // eView::H, 360 for the player's view
struct FlareDefinition // Only the start
{
	float MinSize;
	float MaxSize;
};
struct FlareDefinitionEntry
{
	FlareDefinition* Definition;
	int pad;
};

// Materials
#define _DefaultLightMaterial ADDR(0x9DFA10)              // eLightMaterial*
// PS3 symbols, the arcade's has 8 more bytes at the end
struct eLightMaterial
{
	void* PlatInfo;
	eLightMaterial* Next;
	eLightMaterial* Prev;
	unsigned int NameHash;
	unsigned int Version;
	char Name[64];
	float DiffusePower;
	float DiffuseClamp;
	float DiffuseFlakes;
	float DiffuseVinylScale;
	float DiffuseMinScale;
	float DiffuseMinR;
	float DiffuseMinG;
	float DiffuseMinB;
	float DiffuseMaxScale;
	float DiffuseMaxR;
	float DiffuseMaxG;
	float DiffuseMaxB;
	float DiffuseMinA;
	float DiffuseMaxA;
	float SpecularPower;
	float SpecularFlakes;
	float SpecularVinylScale;
	float SpecularMinScale;
	float SpecularMinR;
	float SpecularMinG;
	float SpecularMinB;
	float SpecularMaxScale;
	float SpecularMaxR;
	float SpecularMaxG;
	float SpecularMaxB;
	float EnvmapPower;
	float EnvmapClamp;
	float EnvmapVinylScale;
	float EnvmapMinScale;
	float EnvmapMinR;
	float EnvmapMinG;
	float EnvmapMinB;
	float EnvmapMaxScale;
	float EnvmapMaxR;
	float EnvmapMaxG;
	float EnvmapMaxB;
	float VinylLuminanceMinScale;
	float VinylLuminanceMaxScale;
	char padEC[8];
};
static_assert(offsetof(eLightMaterial, DiffuseMinScale) == 0x64);
static_assert(offsetof(eLightMaterial, DiffuseMaxScale) == 0x74);
static_assert(offsetof(eLightMaterial, EnvmapMaxScale) == 0xD4);
static_assert(sizeof(eLightMaterial) == 0xF4);
#define HDREFLECTIONS_SIGN_DISTANCE ADDR(0x73344A)        // fcomp flt_94EF44 (22500, squared metres)
inline const GameAddress EnvMapBrightness_Operands[] = { 0x6CEE69, 0x6CEE7F, 0x6CEE95, 0x6CEEBA, 0x6CEEF0, 0x6CEF0A }; // fmul flt_8A91B0 (0.5)

// Visual treatment lookup textures
#define _VisualTreatmentFilters ADDR(0xB0B588)            // IDirect3DVolumeTexture9*[4], FILTER0-3
inline const GameAddress VisualTreatment_SetParameters_Calls[] = { 0x6D6159, 0x6F5D7B, 0x6F5E6F }; // sub_6CE3B0: final render, mirror, PiP

// Real reflections in the front end: the game only makes them in races
#define HDREFLECTIONS_RACING_CHECK_CUBEMAP ADDR(0x6DB824) // jnz (GameFlowState != racing)
#define HDREFLECTIONS_RACING_CHECK_SKY ADDR(0x6DB02E)
#define HDREFLECTIONS_RACING_CHECK_CARS ADDR(0x6E7DFF)
#define HDREFLECTIONS_FE_FARZ 160000.0f

// Road reflection blur
#define HDREFLECTIONS_BLUR_DOWNSCALE_CALL ADDR(0x6DAD94)  // sub_6DAC60: call sub_6EF630 (DownScale4x4, also used by bloom and depth of field)
#define HDREFLECTIONS_BLUR_DOWNSCALE_X ADDR(0x6E631B)     // sub_6E6300: fdivr flt_8A8D84 (1 / size)
#define HDREFLECTIONS_BLUR_DOWNSCALE_Y ADDR(0x6E632F)
#define HDREFLECTIONS_BLUR_TWOPASS ADDR(0x6E605E)         // sub_6E6040: same, only used by the road reflection

inline SceneryCullEntry*(__thiscall* GrandSceneryCullInfo_AddView)(void* CullInfo, eView* View, unsigned int Flags) = (SceneryCullEntry*(__thiscall*)(void*, eView*, unsigned int))ADDR(0x735DC0);
inline int(__cdecl* GetLargestPowerOfTwo)(int Size) = (int(__cdecl*)(int))ADDR(0x6C40D0);
inline void(__cdecl* eFlushModels)() = (void(__cdecl*)())ADDR(0x6DA710);
inline void(__cdecl* eRenderVehicles)(eView* View, int Reflection) = (void(__cdecl*)(eView*, int))ADDR(0x757940);
inline void(__cdecl* RenderVehicleFlares)(eView* View, int Reflection, int RenderFlareFlags) = (void(__cdecl*)(eView*, int, int))ADDR(0x7606B0);
inline eLightMaterial*(__cdecl* elGetLightMaterial)(unsigned int NameHash, int ReturnDefault) = (eLightMaterial*(__cdecl*)(unsigned int, int))ADDR(0x6EE430);
inline HRESULT(__stdcall* D3DXLoadSurfaceFromSurface_Game)(void* DestSurface, const void* DestPalette, const RECT* DestRect, void* SrcSurface, const void* SrcPalette, const RECT* SrcRect, DWORD Filter, DWORD ColorKey) = (HRESULT(__stdcall*)(void*, const void*, const RECT*, void*, const void*, const RECT*, DWORD, DWORD))ADDR(0x796BDC);

inline injector::hook_back<BOOL(__cdecl*)()> hb_CreateCubemap;
inline injector::hook_back<decltype(GrandSceneryCullInfo_AddView)> hb_AddView;
inline injector::hook_back<decltype(eFlushModels)> hb_RoadSceneryFlush;
inline injector::hook_back<void(__cdecl*)(eView*)> hb_RoadFlarePool;
inline injector::hook_back<decltype(RenderVehicleFlares)> hb_RoadVehicleFlares;
inline injector::hook_back<void(__thiscall*)(void* RenderInfo, eView* View, void* Matrix, unsigned int Arg3)> hb_CarHeadlights;
inline injector::hook_back<void(__thiscall*)(void* FlareManager, void* Arg1, int Arg2)> hb_MirrorDrawBatch;
inline injector::hook_back<void(__cdecl*)(eView*)> hb_XenonEmitters;
inline injector::hook_back<void(__cdecl*)(eView* View, BYTE* Flare, int, int, int, int, int, int, int, int)> hb_LightFlare;
inline injector::hook_back<float*(__thiscall*)(float* Axis, float Scale)> hb_FlareAxis;
inline injector::hook_back<void(__cdecl*)(int, int, int, BYTE* Effect, int, int, int, int, int, int)> hb_AddModel;
inline injector::hook_back<void(__thiscall*)(void* Effect, int ID, const float* Vector)> hb_SetBrightness; // FXLEffect::SetVectorFA
inline injector::hook_back<int(__cdecl*)(void* CullInfo)> hb_Frame;
inline injector::hook_back<int(__thiscall*)(void* VisualTreatment, void* Effect, int Arg2)> hb_VisualTreatment_SetParameters;
inline injector::hook_back<int(__cdecl*)(void* Source, void* Destination, const char* Technique)> hb_RoadDownScale;

void HDReflections_Install();
bool HDReflections_GetMirrorSize(int* Width, int* Height); // False: the game's size
bool HDReflections_GetPipSize(int* Size);
bool HDReflections_IsCubemapView(int ViewID); // The six sides of the car reflection
float HDReflections_GetCubemapFarZ(int ViewID); // 0 = the camera's
