#include "stdafx.h"
#include "HDReflections.h"
#include "ArcadeCareer.h"
#include "DebugLog.h"
#include "DepthOfField.h"
#include "FEManager.h"
#include "GlobalVariables.h"
#include "ResourceFiles.h"
#include "ScreenPrintf.h"
#include "Settings.h"
#include "EmitterSystem.h"

#define D3DDEVICE_CREATECUBETEXTURE 0x64 / 4
#define D3DTEXTURE_GETSURFACELEVEL 0x48 / 4 // IDirect3DCubeTexture9::GetCubeMapSurface is in the same place
#define D3DUNKNOWN_RELEASE 0x08 / 4
#define D3DPOOL_MANAGED_ 1
#define D3DX_FILTER_DEFAULT_ 0xFFFFFFFF

static void* D3DMethod(void* Object, int Index)
{
	return (*(void***)Object)[Index];
}

static void D3DRelease(void* Object)
{
	if (Object) ((ULONG(__stdcall*)(void*))D3DMethod(Object, D3DUNKNOWN_RELEASE))(Object);
}

static bool IsRacing()
{
	return *(int*)_GameFlowState == GAMEFLOW_STATE_RACING;
}

bool HDReflections_IsCubemapView(int ViewID)
{
	return ViewID >= EVIEW_CUBEMAP_FIRST && ViewID <= EVIEW_CUBEMAP_LAST;
}

// The view of the current render target
static bool IsDrawingCubemap()
{
	RenderTargetEntry* Target = *(RenderTargetEntry**)_CurrentRenderTarget;
	return Target && HDReflections_IsCubemapView(Target->ViewID);
}

// --- Resolutions ---
// Screen sizes come from the back buffer instead of the desktop, so windows and other resolutions get matching reflections
static int ScaleSize(int Size, float Scale)
{
	int Scaled = (int)(Size * Scale);
	return Scaled < 1 ? 1 : Scaled;
}

static int GetCubemapSize()
{
	int Size = ScaleSize(HDR.AutoRes ? *(int*)_BackBufferHeight : HDR.CubemapRes, HDR.CubemapScale);
	if (Size < 16) Size = 16;
	if (HDR.OldGPUCompatibility)
	{
		int PowerOfTwo = 16;
		while (PowerOfTwo * 2 <= Size) PowerOfTwo *= 2;
		Size = PowerOfTwo;
	}
	return Size;
}

bool HDReflections_GetMirrorSize(int* Width, int* Height)
{
	if (!HDReflections) return false;
	// They come in with the game's size
	*Width = ScaleSize(HDR.AutoRes ? *(int*)_BackBufferWidth / 2 : HDR.MirrorResX ? HDR.MirrorResX : *Width, HDR.MirrorScale);
	*Height = ScaleSize(HDR.AutoRes ? *(int*)_BackBufferHeight / 6 : HDR.MirrorResY ? HDR.MirrorResY : *Height, HDR.MirrorScale);
	return true;
}

bool HDReflections_GetPipSize(int* Size)
{
	if (!HDReflections) return false;
	*Size = ScaleSize(HDR.AutoRes ? *(int*)_BackBufferHeight / 2 : HDR.PIPRes, HDR.PIPScale);
	return true;
}

// 0x6CB2CC, 0x6CB2EB: the sizes of the road reflection's texture, and of its view (sub_6CD210 runs after it)
static bool IsVanillaRoadSize()
{
	return !HDReflections || !HDR.AutoRes && (!HDR.RoadResX || !HDR.RoadResY);
}

// The game's texture is the largest power of two in a third of the screen, but it always draws 320 x 240 into it.
// Screens up to 1535 wide get a smaller texture: the 320 x 240 doesn't fit, so all of it is used. On wider ones (512 x 256 and up)
// the reflections only fill its top left corner, while the road still shows the whole texture: they move away from their lights and end at a line. PC does it too.
static int __cdecl RoadWidth_Hook(int Size)
{
	if (IsVanillaRoadSize() && !RoadReflectionFix) return GetLargestPowerOfTwo(Size); // The view stays at 320 x 240 too
	int Width = IsVanillaRoadSize() ? GetLargestPowerOfTwo(Size) : ScaleSize(HDR.AutoRes ? *(int*)_BackBufferWidth : HDR.RoadResX, HDR.RoadScale);
	injector::WriteMemory<int>(HDREFLECTIONS_ROAD_VIEWPORT_WIDTH_1, Width, true);
	injector::WriteMemory<int>(HDREFLECTIONS_ROAD_VIEWPORT_WIDTH_2, Width, true);
	return Width;
}

static int __cdecl RoadHeight_Hook(int Size)
{
	if (IsVanillaRoadSize() && !RoadReflectionFix) return GetLargestPowerOfTwo(Size);
	int Height = IsVanillaRoadSize() ? GetLargestPowerOfTwo(Size) : ScaleSize(HDR.AutoRes ? *(int*)_BackBufferHeight : HDR.RoadResY, HDR.RoadScale);
	injector::WriteMemory<int>(HDREFLECTIONS_ROAD_VIEWPORT_HEIGHT_1, Height, true);
	injector::WriteMemory<int>(HDREFLECTIONS_ROAD_VIEWPORT_HEIGHT_2, Height, true);
	return Height;
}

// --- Front end cubemap ---
// Copies the garage's six pictures into the cube texture, like the game's callback
static void CopyFrontEndFaces()
{
	void* Cube = *(void**)_FEEnvMapCubeTexture;
	void* FEManager = *(void**)_FEManager_mInstance;
	if (!Cube || !FEManager) return;

	const char* Prefix = FEManager_GetGaragePrefixFromType(FEManager, FEManager_GetGarageType(FEManager));
	if (!Prefix || !*Prefix) return;
	// The main garage's pictures have X and Z swapped. The mod renames the game's face names for good when the main garage loads,
	// so the other garages get swapped ones too; here it's only done for the main garage.
	bool SwapFaces = HDR.FECubemapFix && !strcmp(Prefix, HDREFLECTIONS_MAIN_GARAGE);
	static const int SwappedFaces[6] = { 4, 5, 2, 3, 0, 1 };

	const char** FaceNames = (const char**)_FEEnvMapFaceNames;
	for (int i = 0; i < 6; i++)
	{
		const char* FaceName = FaceNames[SwapFaces ? SwappedFaces[i] : i];
		TextureInfo* Texture = (TextureInfo*)GetTextureInfo(bStringHashf("%s_%s", Prefix, FaceName), 0, 0);
		if (!Texture || !Texture->PlatInfo || !Texture->PlatInfo->pD3DTexture)
		{
			DebugLog("HDReflections: no %s_%s picture for the front end cubemap", Prefix, FaceName);
			continue;
		}

		void* Source = nullptr;
		void* Face = nullptr;
		void* Picture = Texture->PlatInfo->pD3DTexture;
		((HRESULT(__stdcall*)(void*, UINT, void**))D3DMethod(Picture, D3DTEXTURE_GETSURFACELEVEL))(Picture, 0, &Source);
		((HRESULT(__stdcall*)(void*, int, UINT, void**))D3DMethod(Cube, D3DTEXTURE_GETSURFACELEVEL))(Cube, i, 0, &Face);
		if (Source && Face)
		{
			HRESULT Result = D3DXLoadSurfaceFromSurface_Game(Face, nullptr, nullptr, Source, nullptr, nullptr, D3DX_FILTER_DEFAULT_, 0);
			if (FAILED(Result)) DebugLog("HDReflections: copying %s_%s failed (%08X)", Prefix, FaceName, Result);
		}
		D3DRelease(Source);
		D3DRelease(Face);
	}
}

// Called when each of the six pictures is loaded (sub_6C5C70 resets the count)
static void __cdecl FrontEndFaceLoaded(void*)
{
	if (++*(unsigned char*)_FEEnvMapFacesLoaded >= 6) CopyFrontEndFaces();
}

static void CreateFrontEndCubemap()
{
	void* Device = *(void**)_g_D3DDevice;
	int Size = HDR.FECubemapRes & ~3; // DXT1 blocks
	if (!Device || Size < 4) return;

	auto CreateCubeTexture = (HRESULT(__stdcall*)(void*, UINT, UINT, DWORD, int, int, void**, HANDLE*))D3DMethod(Device, D3DDEVICE_CREATECUBETEXTURE);
	HRESULT Result = CreateCubeTexture(Device, Size, 1, 0, *(int*)_FEEnvMapFormat, D3DPOOL_MANAGED_, (void**)_FEEnvMapCubeTexture, nullptr);
	if (FAILED(Result))
	{
		DebugLog("HDReflections: creating the %d front end cubemap failed (%08X)", Size, Result);
		*(void**)_FEEnvMapCubeTexture = nullptr;
	}
}

// 0x6CBC12
static BOOL __cdecl CreateCubemap_Hook()
{
	void* FrontEndCube = *(void**)_FEEnvMapCubeTexture; // The game forgets it here. It's a managed texture, so it survives the device reset
	bool Available = *(bool*)_CarCubemapAvailable;
	int Enable = *(int*)_g_CarEnvironmentMapEnable;
	int UpdateRate = *(int*)_g_CarEnvironmentMapUpdateRate;

	int Size = GetCubemapSize();
	injector::WriteMemory<int>(HDREFLECTIONS_CUBEMAP_SIZE, Size - 16, true);
	BOOL Result = hb_CreateCubemap.fun();
	if (!Result && Available && Size > HDREFLECTIONS_CUBEMAP_FALLBACK_SIZE)
	{
		// The game turns car reflections off when it fails: try its own size first
		DebugLog("HDReflections: creating the %d cubemap failed, trying %d", Size, HDREFLECTIONS_CUBEMAP_FALLBACK_SIZE);
		*(bool*)_CarCubemapAvailable = Available;
		*(int*)_g_CarEnvironmentMapEnable = Enable;
		*(int*)_g_CarEnvironmentMapUpdateRate = UpdateRate;
		injector::WriteMemory<int>(HDREFLECTIONS_CUBEMAP_SIZE, HDREFLECTIONS_CUBEMAP_FALLBACK_SIZE - 16, true);
		Result = hb_CreateCubemap.fun();
	}

	if (FrontEndCube) *(void**)_FEEnvMapCubeTexture = FrontEndCube;
	else CreateFrontEndCubemap();
	return Result;
}

// --- Scenery detail ---
// 0x6C618C, 0x6C61CB, 0x6C621E, 0x6C6235
static SceneryCullEntry* __fastcall AddView_Hook(void* CullInfo, void*, eView* View, unsigned int Flags)
{
	SceneryCullEntry* Entry = hb_AddView.fun(CullInfo, View, Flags);
	if (HDReflections_IsCubemapView(View->ID))
	{
		bool FrontEnd = !IsRacing();
		if (FrontEnd ? HDR.RealFrontEndReflections : HDR.ImproveReflectionLOD)
		{
			Entry->Flags = (Entry->Flags & ~SCENERYCULL_CUBEMAP) | (Flags & SCENERYCULL_CUBEMAP) | SCENERYCULL_MAIN_VIEW;
			if (FrontEnd) Entry->Flags &= ~SCENERYCULL_LOW_DETAIL;
		}
	}
	else if (View->ID == EVIEW_PLAYER1_RVM && HDR.ImproveReflectionLOD)
		Entry->Flags = (Entry->Flags & ~SCENERYCULL_MIRROR) | SCENERYCULL_MAIN_VIEW;
	return Entry;
}

// --- Cars and their lights in the road reflection ---
enum RoadFlarePass
{
	ROADFLARES_NONE,
	ROADFLARES_HEADLIGHTS, // The game's: the headlight textures, after the blur
	ROADFLARES_FLARES, // Before the blur: the light flares
};
static int CurrentRoadFlarePass = ROADFLARES_NONE;

static bool IsRoadReflection(eView* View)
{
	return View == (eView*)_RoadReflectionView;
}

// 0x6DACFB
static void __cdecl RoadSceneryFlush_Hook()
{
	hb_RoadSceneryFlush.fun();
	*(int*)_RenderPass = 3;
	eRenderVehicles((eView*)_RoadReflectionView, 1);
	eFlushModels();
	*(int*)_RenderPass = 2;
}

// 0x6DAD4D
static void __cdecl RoadFlarePool_Hook(eView* View)
{
	hb_RoadFlarePool.fun(View);
	CurrentRoadFlarePass = ROADFLARES_FLARES;
	RenderVehicleFlares(View, 2, 0);
	CurrentRoadFlarePass = ROADFLARES_NONE;
	eFlushModels();
}

// 0x6DAE34
static void __cdecl RoadVehicleFlares_Hook(eView* View, int Reflection, int RenderFlareFlags)
{
	CurrentRoadFlarePass = ROADFLARES_HEADLIGHTS;
	hb_RoadVehicleFlares.fun(View, Reflection, RenderFlareFlags);
	CurrentRoadFlarePass = ROADFLARES_NONE;
}

// 0x756B77
static void __fastcall CarHeadlights_Hook(void* RenderInfo, void*, eView* View, void* Matrix, unsigned int Arg3)
{
	if (IsRoadReflection(View) && CurrentRoadFlarePass == ROADFLARES_FLARES) return;
	hb_CarHeadlights.fun(RenderInfo, View, Matrix, Arg3);
}

// 0x6DAFAE: particles in the mirror, after everything else in it
static void __fastcall MirrorDrawBatch_Hook(void* FlareManager, void*, void* Arg1, int Arg2)
{
	hb_MirrorDrawBatch.fun(FlareManager, Arg1, Arg2);
	if (!*(int*)_g_ParticleSystemEnable) return;
	EmitterSystem_Render((void*)_g_EmitterSystem, (eView*)_MirrorView);
	eFlushModels();
}

// 0x6FE8F4: these only go with the player's view
static void __cdecl XenonEmitters_Hook(eView* View)
{
	if (View->ID == EVIEW_PLAYER1) hb_XenonEmitters.fun(View);
}

// --- Light flares ---
static eView* CurrentFlareView = nullptr;

// 0x6F3D10, 0x6F5B40
static void __cdecl LightFlare_Hook(eView* View, BYTE* Flare, int A3, int A4, int A5, int A6, int A7, int A8, int A9, int A10)
{
	float H = View->H;
	FlareDefinition* Definition = nullptr;
	FlareDefinition Original = {};
	if (HDReflections_IsCubemapView(View->ID))
	{
		// Bigger brake light flares
		if (HDR.ReflectionContrast) View->H = HDREFLECTIONS_CUBEMAP_FLARE_H;

		int Type = Flare[LIGHTFLARE_TYPE];
		if (HDR.CopFlareScale != 0.0f && (Type == FLARE_TYPE_COP_BLUE || Type == FLARE_TYPE_COP_RED))
		{
			Definition = ((FlareDefinitionEntry*)_FlareDefinitions)[Type].Definition;
			Original = *Definition;
			Definition->MinSize = Definition->MaxSize = (Original.MaxSize - Original.MinSize) * HDR.CopFlareScale + Original.MinSize;
		}
	}

	CurrentFlareView = View;
	hb_LightFlare.fun(View, Flare, A3, A4, A5, A6, A7, A8, A9, A10);
	CurrentFlareView = nullptr;

	View->H = H;
	if (Definition) *Definition = Original;
}

// 0x75742B
static void __cdecl CarLightFlare_Hook(eView* View, BYTE* Flare, int A3, int A4, int A5, int A6, int A7, int A8, int A9, int A10)
{
	if (HDR.RestoreDetails && IsRoadReflection(View) && CurrentRoadFlarePass != ROADFLARES_FLARES) return;
	LightFlare_Hook(View, Flare, A3, A4, A5, A6, A7, A8, A9, A10);
}

// 0x6F3955: without the rotation, the flares in the car reflection are upside down
static float* __fastcall FlareAxis_Hook(float* Axis, void*, float Scale)
{
	if (CurrentFlareView && HDReflections_IsCubemapView(CurrentFlareView->ID)) Scale = -Scale;
	return hb_FlareAxis.fun(Axis, Scale);
}

// --- Car reflection shader ---
// 0x6D8208: the normal mapped world shader in place of the reflection one
static void __cdecl AddModel_Hook(int A1, int A2, int A3, BYTE* Effect, int A5, int A6, int A7, int A8, int A9, int A10)
{
	if (Effect && *(int*)(Effect + EFFECT_ID) == EFFECT_ID_WORLDREFLECT && IsDrawingCubemap())
	{
		BYTE* NormalMap = ((BYTE**)_ShaderEffects)[EFFECT_ID_WORLDNORMALMAP];
		if (NormalMap) Effect = NormalMap;
	}
	hb_AddModel.fun(A1, A2, A3, Effect, A5, A6, A7, A8, A9, A10);
}

// cvVertexPowerBrightness: x = power, y = brightness
static void SetBrightness(void* Effect, int ID, const float* Vector, float Power, float Brightness)
{
	float Adjusted[4] = { Vector[0] + Power, Vector[1] + Brightness, Vector[2], Vector[3] };
	hb_SetBrightness.fun(Effect, ID, Adjusted);
}

// 0x6EF82D
static void __fastcall WorldBrightness_Hook(void* Effect, void*, int ID, const float* Vector)
{
	if (IsDrawingCubemap()) SetBrightness(Effect, ID, Vector, 0.0f, HDR.ReflectionContrast == HDR_CONTRAST_PS3 ? -0.5f : -1.6f);
	else hb_SetBrightness.fun(Effect, ID, Vector);
}

// 0x6F0573
static void __fastcall NormalMapBrightness_Hook(void* Effect, void*, int ID, const float* Vector)
{
	if (!IsDrawingCubemap()) hb_SetBrightness.fun(Effect, ID, Vector);
	else if (IsRacing()) SetBrightness(Effect, ID, Vector, 0.0f, -0.95f);
	else SetBrightness(Effect, ID, Vector, 2.5f, -1.0f);
}

// 0x6F0642
static void __fastcall SkyBrightness_Hook(void* Effect, void*, int ID, const float* Vector)
{
	if (!IsRacing() && IsDrawingCubemap()) SetBrightness(Effect, ID, Vector, 0.0f, -1.75f);
	else hb_SetBrightness.fun(Effect, ID, Vector);
}

// --- Every frame ---
static float EnvMapBrightness = 0.5f; // The game's

static void UpdateChrome()
{
	eLightMaterial* Chrome = elGetLightMaterial(bStringHash("CHROME"), 0);
	if (!Chrome) return;

	bool On = *(int*)_g_ShaderDetailLevel == 3 && *(int*)_g_CarEnvironmentMapUpdateRate > 0 && *(int*)_g_CarEnvironmentMapEnable > 0;
	Chrome->EnvmapMaxScale = On ? 6.0f : 1.0f;
	Chrome->DiffuseMaxScale = On ? 0.125f : 1.0f;
	Chrome->DiffuseMinScale = On ? 0.25f : 1.0f;
}

// 0x6DB7E7
static int __cdecl Frame_Hook(void* CullInfo)
{
	bool DarkFrontEnd = HDR.RealFrontEndReflections && !HDR.ReflectionContrast && !IsRacing();
	EnvMapBrightness = (DarkFrontEnd ? 0.15f : 0.5f) * HDR.VehicleReflectionBrightness;

	if (HDR.TrafficSignFix)
	{
		eLightMaterial* Default = *(eLightMaterial**)_DefaultLightMaterial;
		if (Default) Default->DiffuseMaxScale = 8.0f; // Traffic signs use it
	}
	if (HDR.RealisticChrome) UpdateChrome();
	if (HDR.ReflectionContrast)
	{
		BYTE* CarEffect = *(BYTE**)_CarEffect;
		if (CarEffect) *(int*)(CarEffect + EFFECT_LOW_TECHNIQUE) = EFFECT_LOW_TECHNIQUE_ON; // For the traffic signs
	}
	return hb_Frame.fun(CullInfo);
}

float HDReflections_GetCubemapFarZ(int ViewID)
{
	return HDReflections && HDR.RealFrontEndReflections && !IsRacing() && HDReflections_IsCubemapView(ViewID) ? HDREFLECTIONS_FE_FARZ : 0.0f;
}

// --- Visual treatment ---
// 0x6D6159, 0x6F5D7B, 0x6F5E6F: the function gives FILTER0 to the shader
static int __fastcall VisualTreatment_SetParameters_Hook(void* VisualTreatment, void*, void* Effect, int Arg2)
{
	void** Filters = (void**)_VisualTreatmentFilters;
	int Filter = IsRacing() ? HDR.ReplaceVisualTreatmentIG : HDR.ReplaceVisualTreatmentFE;
	void* Original = Filters[0];
	if (Filter > 0 && Filters[Filter]) Filters[0] = Filters[Filter];
	int Result = hb_VisualTreatment_SetParameters.fun(VisualTreatment, Effect, Arg2);
	Filters[0] = Original;
	return Result;
}

// --- Road reflection blur ---
// The blur steps are 1 / size: the strength takes the 1's place while the road reflection is blurred, bloom and depth of field keep theirs
static float DownScaleStep = 1.0f;

// 0x6DAD94
static int __cdecl RoadDownScale_Hook(void* Source, void* Destination, const char* Technique)
{
	DownScaleStep = HDR.ReflectionBlurStrength;
	int Result = hb_RoadDownScale.fun(Source, Destination, Technique);
	DownScaleStep = 1.0f;
	return Result;
}

void HDReflections_Install()
{
	if (HDReflections || RoadReflectionFix)
	{
		injector::MakeCALL(HDREFLECTIONS_ROAD_WIDTH_CALL, RoadWidth_Hook, true);
		injector::MakeCALL(HDREFLECTIONS_ROAD_HEIGHT_CALL, RoadHeight_Hook, true);
	}
	if (!HDReflections) return;

	// Resolutions and the front end cubemap
	hb_CreateCubemap.fun = injector::MakeCALL(HDREFLECTIONS_CUBEMAP_CALL, CreateCubemap_Hook, true).get();
	injector::WriteMemory<void*>(HDREFLECTIONS_FECUBEMAP_CALLBACK, (void*)FrontEndFaceLoaded, true);

	if (HDR.ImproveReflectionLOD || HDR.RealFrontEndReflections)
	{
		for (DWORD Call : GrandSceneryCullInfo_AddView_Calls) hb_AddView.fun = injector::MakeCALL(Call, AddView_Hook, true).get();
		if (HDR.ImproveReflectionLOD) injector::WriteMemory<BYTE>(HDREFLECTIONS_LOW_DETAIL_TEST, 0x10, true);
	}

	if (HDR.RestoreDetails)
	{
		hb_RoadSceneryFlush.fun = injector::MakeCALL(HDREFLECTIONS_ROAD_SCENERY_FLUSH_CALL, RoadSceneryFlush_Hook, true).get();
		hb_RoadFlarePool.fun = injector::MakeCALL(HDREFLECTIONS_ROAD_FLAREPOOL_CALL, RoadFlarePool_Hook, true).get();
		hb_RoadVehicleFlares.fun = injector::MakeCALL(HDREFLECTIONS_ROAD_VEHICLEFLARES_CALL, RoadVehicleFlares_Hook, true).get();
		hb_CarHeadlights.fun = injector::MakeCALL(HDREFLECTIONS_CAR_HEADLIGHTS_CALL, CarHeadlights_Hook, true).get();
		if (HDR.RestoreDetails >= HDR_DETAILS_MIRROR_PARTICLES)
		{
			hb_MirrorDrawBatch.fun = injector::MakeCALL(HDREFLECTIONS_MIRROR_DRAWBATCH_CALL, MirrorDrawBatch_Hook, true).get();
			hb_XenonEmitters.fun = injector::MakeCALL(HDREFLECTIONS_XENON_EMITTERS_CALL, XenonEmitters_Hook, true).get();
		}
	}

	// Light flares
	hb_LightFlare.fun = injector::MakeCALL(HDREFLECTIONS_FLARE_CALL_1, LightFlare_Hook, true).get();
	injector::MakeCALL(HDREFLECTIONS_FLARE_CALL_2, LightFlare_Hook, true);
	injector::MakeCALL(HDREFLECTIONS_CAR_FLARE_CALL, CarLightFlare_Hook, true);
	if (HDR.TrueFlareSize) injector::MakeNOP(HDREFLECTIONS_FLARESIZE_CUBEMAP, 2, true);
	if (HDR.TrueFlareSize >= HDR_FLARESIZE_MIRROR) injector::MakeNOP(HDREFLECTIONS_FLARESIZE_MIRROR, 2, true);
	if (HDR.DisableFlareRotation)
	{
		injector::WriteMemory<float>(_FlareRotation, 0.0f, true);
		hb_FlareAxis.fun = injector::MakeCALL(HDREFLECTIONS_FLARE_AXIS_CALL, FlareAxis_Hook, true).get();
	}

	if (HDR.ReflectionContrast)
	{
		hb_AddModel.fun = injector::MakeCALL(HDREFLECTIONS_ADDMODEL_CALL, AddModel_Hook, true).get();
		hb_SetBrightness.fun = injector::MakeCALL(HDREFLECTIONS_BRIGHTNESS_WORLD_CALL, WorldBrightness_Hook, true).get();
		injector::MakeCALL(HDREFLECTIONS_BRIGHTNESS_NORMALMAP_CALL, NormalMapBrightness_Hook, true);
		injector::MakeCALL(HDREFLECTIONS_BRIGHTNESS_SKY_CALL, SkyBrightness_Hook, true);
	}

	if (HDR.ForceEnvironmentMap)
	{
		static int CubemapIndex;
		CubemapIndex = HDR.ForceEnvironmentMap - 1;
		injector::WriteMemory<int*>(HDREFLECTIONS_CUBEMAP_INDEX, &CubemapIndex, true);
	}

	// The alignment itself is in UpdateProjMatrix_Hook (eViewPlatInfo.cpp)
	if (HDR.AlignmentFix || HDR.AspectRatioFix)
	{
		float PullAmount = !HDR.AspectRatioFix ? ENVMAP_PULL_ALIGNMENT_ONLY : HDR.AlignmentFix ? ENVMAP_PULL_ALIGNED : ENVMAP_PULL_ASPECT_ONLY;
		injector::WriteMemory<float>(_EnvMapPullAmount, PullAmount, true);
	}

	if (HDR.RestoreSkybox)
	{
		static float SkyCubemapScale = 0.005f;
		injector::WriteMemory<float*>(HDREFLECTIONS_SKY_CUBEMAP_SCALE, &SkyCubemapScale, true);
		injector::WriteMemory<float>(_SkyRoadScale, HDREFLECTIONS_SKY_ROAD_SCALE, true);
	}

	if (HDR.EnableMirror) injector::WriteMemory<int>(HDREFLECTIONS_MIRROR_DEFAULT, 1, true);

	if (HDR.RealFrontEndReflections)
	{
		injector::MakeNOP(HDREFLECTIONS_RACING_CHECK_CUBEMAP, 2, true);
		injector::MakeNOP(HDREFLECTIONS_RACING_CHECK_SKY, 2, true);
		injector::MakeNOP(HDREFLECTIONS_RACING_CHECK_CARS, 2, true);
	}

	if (HDR.ReplaceVisualTreatmentIG || HDR.ReplaceVisualTreatmentFE)
	{
		for (DWORD Call : VisualTreatment_SetParameters_Calls) hb_VisualTreatment_SetParameters.fun = injector::MakeCALL(Call, VisualTreatment_SetParameters_Hook, true).get();
	}

	if (HDR.TrafficSignFix)
	{
		static float SignDistance = 45000.0f;
		injector::WriteMemory<float*>(HDREFLECTIONS_SIGN_DISTANCE, &SignDistance, true);
	}

	if (HDR.ReflectionBlurStrength >= 0.0f)
	{
		injector::WriteMemory<float*>(HDREFLECTIONS_BLUR_DOWNSCALE_X, &DownScaleStep, true);
		injector::WriteMemory<float*>(HDREFLECTIONS_BLUR_DOWNSCALE_Y, &DownScaleStep, true);
		injector::WriteMemory<float*>(HDREFLECTIONS_BLUR_TWOPASS, &HDR.ReflectionBlurStrength, true);
		hb_RoadDownScale.fun = injector::MakeCALL(HDREFLECTIONS_BLUR_DOWNSCALE_CALL, RoadDownScale_Hook, true).get();
	}

	for (DWORD Operand : EnvMapBrightness_Operands) injector::WriteMemory<float*>(Operand, &EnvMapBrightness, true);
	hb_Frame.fun = injector::MakeCALL(HDREFLECTIONS_FRAME_CALL, Frame_Hook, true).get();
}
