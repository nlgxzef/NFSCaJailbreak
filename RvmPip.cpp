#include "stdafx.h"
#include "RvmPip.h"
#include "FELayout.h"
#include "VideoSettings.h"
#include "WidescreenHUD.h"
#include "GlobalVariables.h"
#include "DebugLog.h"
#include "PCFNGs.h"
#include "HDReflections.h"
#include "FEOption.h"
#include "FEOptionsStateManager.h"
#include "eViewPlatInfo.h"
#include <map>
#include <cmath>

// IDirect3DDevice9 and resource vtable calls
#define D3DDEVICE_CREATETEXTURE 0x5C / 4
#define D3DDEVICE_CREATEDEPTHSTENCILSURFACE 0x74 / 4
#define D3DTEXTURE_GETSURFACELEVEL 0x48 / 4
#define D3DUNKNOWN_RELEASE 0x08 / 4
#define D3DUSAGE_RENDERTARGET_ 1
#define D3DPOOL_DEFAULT_ 0

static void* RvmPip_Method(void* Object, int Index)
{
	return (*(void***)Object)[Index];
}

static void RvmPip_Release(DWORD Address)
{
	void* Object = *(void**)Address;
	if (!Object) return;
	((ULONG(__stdcall*)(void*))RvmPip_Method(Object, D3DUNKNOWN_RELEASE))(Object);
	*(void**)Address = nullptr;
}

// A render target texture, its level 0 surface and a depth surface of the same size, like PC
static bool RvmPip_Create(void* Device, int Width, int Height, int Format, int DepthFormat, BOOL DiscardDepth, DWORD Texture, DWORD Surface, DWORD Depth)
{
	if (*(void**)Texture) return true;
	auto CreateTexture = (HRESULT(__stdcall*)(void*, UINT, UINT, UINT, DWORD, int, int, void**, HANDLE*))RvmPip_Method(Device, D3DDEVICE_CREATETEXTURE);
	auto CreateDepth = (HRESULT(__stdcall*)(void*, UINT, UINT, int, int, DWORD, BOOL, void**, HANDLE*))RvmPip_Method(Device, D3DDEVICE_CREATEDEPTHSTENCILSURFACE);

	HRESULT Result = CreateTexture(Device, Width, Height, 1, D3DUSAGE_RENDERTARGET_, Format, D3DPOOL_DEFAULT_, (void**)Texture, nullptr);
	if (SUCCEEDED(Result))
	{
		void* TextureObject = *(void**)Texture;
		Result = ((HRESULT(__stdcall*)(void*, UINT, void**))RvmPip_Method(TextureObject, D3DTEXTURE_GETSURFACELEVEL))(TextureObject, 0, (void**)Surface);
	}
	if (SUCCEEDED(Result)) Result = CreateDepth(Device, Width, Height, DepthFormat, 0, 0, DiscardDepth, (void**)Depth, nullptr);
	if (FAILED(Result))
	{
		DebugLog("RvmPip: creating a %dx%d render target failed (%08X)", Width, Height, Result);
		RvmPip_Release(Depth);
		RvmPip_Release(Surface);
		RvmPip_Release(Texture);
		return false;
	}
	return true;
}

// The largest power of two up to a third of the screen size (PC sub_70DAB0)
static int RvmPip_RvmSize(int ScreenSize)
{
	int Third = ScreenSize / 3;
	if (Third < 1) return 1;
	return 1 << (int)floor(log2((double)Third));
}

// sub_6CBBF0 calls it after the other render targets, before the render target table reads them
int __cdecl RvmPip_RenderTargetTable_Hook()
{
	void* Device = *(void**)_g_D3DDevice;
	if (Device)
	{
		int Width = *(int*)_BackBufferWidth;
		int Height = *(int*)_BackBufferHeight;
		if (Width > 0 && Height > 0 && !*(void**)_RvmTexture)
		{
			*(int*)_RvmWidth = RvmPip_RvmSize(Width);
			*(int*)_RvmHeight = RvmPip_RvmSize(Height);
			HDReflections_GetMirrorSize((int*)_RvmWidth, (int*)_RvmHeight);
		}
		if (Width > 0 && Height > 0 && !*(void**)_PipTexture && HDReflections_GetPipSize((int*)_PipWidth)) *(int*)_PipHeight = *(int*)_PipWidth;
		RvmPip_Create(Device, *(int*)_RvmWidth, *(int*)_RvmHeight, *(int*)_RvmFormat, *(int*)_RvmDepthFormat, FALSE, _RvmTexture, _RvmSurface, _RvmDepth);
		RvmPip_Create(Device, *(int*)_PipWidth, *(int*)_PipHeight, *(int*)_PipFormat, *(int*)_PipDepthFormat, TRUE, _PipTexture, _PipSurface, _PipDepth);
	}
	return hb_RvmPip_RenderTargetTable.fun();
}

// The quads are placed for a 4:3 screen, the HUD frames around them follow the FE layout (FixHUD keeps the HUD 4:3) and the PiP's
// frame is in the HUD's left side, which the widescreen scripts move. Place them the same way.
static void RvmPip_PlaceQuad(float* X, float* Y, float* Width, float* Height, float MoveX)
{
	FELayout Layout;
	GetFELayout(&Layout);

	float Left = *X * FE_WIDTH + MoveX;
	float Bottom = (1.0f - *Y) * FE_HEIGHT; // FE Y goes down
	ApplyFELayoutToPoint(&Left, &Bottom, Layout);
	*X = Left / FE_WIDTH;
	*Y = 1.0f - Bottom / FE_HEIGHT;
	*Width *= Layout.ScaleX;
	*Height *= Layout.ScaleY;
}

double __cdecl RvmPip_RvmQuad_Hook(float* Vertices, float X, float Y, float Width, float Height)
{
	RvmPip_PlaceQuad(&X, &Y, &Width, &Height, 0.0f);
	return hb_RvmPip_RvmQuad.fun(Vertices, X, Y, Width, Height);
}

// PiP quad: 0.275 x 0.275 of a 4:3 screen, placed with the FE layout
#define RVMPIP_PIP_QUAD_WIDTH 0.275f
#define RVMPIP_PIP_QUAD_HEIGHT 0.275f
float RvmPip_GetPipAspect()
{
	int Width = *(int*)_BackBufferWidth;
	int Height = *(int*)_BackBufferHeight;
	if (Width <= 0 || Height <= 0) return 4.0f / 3.0f;
	FELayout Layout;
	GetFELayout(&Layout);
	return (RVMPIP_PIP_QUAD_WIDTH * Layout.ScaleX * Width) / (RVMPIP_PIP_QUAD_HEIGHT * Layout.ScaleY * Height);
}

double __cdecl RvmPip_PipQuad_Hook(float* Vertices, float X, float Y, float Width, float Height)
{
	float MoveX = IsHUDWidescreen() ? -HUD_WIDESCREEN_MOVE * GetWidescreenHUDScale() : 0.0f;
	RvmPip_PlaceQuad(&X, &Y, &Width, &Height, MoveX);
	return hb_RvmPip_PipQuad.fun(Vertices, X, Y, Width, Height);
}

void RvmPip_Install()
{
	hb_RvmPip_RenderTargetTable.fun = injector::MakeCALL(RVMPIP_RENDERTARGETS_CALL, RvmPip_RenderTargetTable_Hook, true).get();
	hb_RvmPip_RvmQuad.fun = injector::MakeCALL(RVMPIP_RVM_QUAD_CALL, RvmPip_RvmQuad_Hook, true).get();
	hb_RvmPip_PipQuad.fun = injector::MakeCALL(RVMPIP_PIP_QUAD_CALL, RvmPip_PipQuad_Hook, true).get();
}

// --- GVR's HUD: mirror and PiP off, their options greyed out ---
static bool __stdcall RvmPip_GetRearviewOn_Hook(int* Value)
{
	if (PCFNGs_IsGVRHUD())
	{
		*Value = 0;
		return true;
	}
	return hb_RvmPip_GetRearviewOn.fun(Value);
}

static bool __stdcall RvmPip_GetPipOn_Hook(int* Value)
{
	if (PCFNGs_IsGVRHUD())
	{
		*Value = 0;
		return true;
	}
	return hb_RvmPip_GetPipOn.fun(Value);
}

// A copy of the option's vtable per original vtable: Enable and Draw keep it greyed out (no input) while GVR's HUD is used
struct RvmPipOptionVtable
{
	void* Methods[RVMPIP_FEWIDGET_VTABLE_SIZE];
	void** Original;
};
static std::map<void**, RvmPipOptionVtable*> RvmPipOptionVtables;

static void** RvmPip_OriginalVtable(FEWidget* Option)
{
	for (auto& [Original, Copy] : RvmPipOptionVtables)
		if (*(void**)Option == Copy->Methods) return Original;
	return *(void***)Option;
}

static void __fastcall RvmPip_Option_Enable(FEWidget* Option, void*, bool Enable)
{
	Option->bEnabled = Enable && !PCFNGs_IsGVRHUD();
}

static int __fastcall RvmPip_Option_Draw(FEWidget* Option)
{
	Option->bEnabled = !PCFNGs_IsGVRHUD();
	return ((int(__thiscall*)(FEWidget*))RvmPip_OriginalVtable(Option)[FEWIDGET_VTABLE_DRAW])(Option);
}

static void RvmPip_SetupOption(FEWidget* Option)
{
	if (!Option) return;
	void** Original = *(void***)Option;
	RvmPipOptionVtable*& Copy = RvmPipOptionVtables[Original];
	if (!Copy)
	{
		Copy = new RvmPipOptionVtable;
		memcpy(Copy->Methods, Original, sizeof(Copy->Methods));
		Copy->Original = Original;
		Copy->Methods[FEWIDGET_VTABLE_ENABLE] = RvmPip_Option_Enable;
		Copy->Methods[FEWIDGET_VTABLE_DRAW] = RvmPip_Option_Draw;
	}
	*(void**)Option = Copy->Methods;
	RvmPip_Option_Draw(Option);
}

static void __fastcall RvmPip_AddRearviewOption_Hook(void* OptionsScreen, void*, int ValueID)
{
	LastDalOption = nullptr;
	hb_RvmPip_AddRearviewOption.fun(OptionsScreen, ValueID);
	RvmPip_SetupOption(LastDalOption);
}

static void __fastcall RvmPip_AddPipOption_Hook(void* OptionsScreen, void*, int ValueID)
{
	LastDalOption = nullptr;
	hb_RvmPip_AddPipOption.fun(OptionsScreen, ValueID);
	RvmPip_SetupOption(LastDalOption);
}

void RvmPip_InstallGVRHUDLock()
{
	hb_RvmPip_GetRearviewOn.fun = injector::MakeCALL(RVMPIP_GETREARVIEWON_CALL, RvmPip_GetRearviewOn_Hook, true).get();
	hb_RvmPip_GetPipOn.fun = injector::MakeCALL(RVMPIP_GETPIPON_CALL, RvmPip_GetPipOn_Hook, true).get();
	if (!hb_AddDalOption_AddOption.fun) hb_AddDalOption_AddOption.fun = injector::MakeCALL(ADDR(0x5687B1), AddDalOption_AddOption_Hook, true).get(); // Remembers the option AddDalOption made
	hb_RvmPip_AddRearviewOption.fun = injector::MakeCALL(RVMPIP_ADDREARVIEWOPTION_CALL, RvmPip_AddRearviewOption_Hook, true).get();
	hb_RvmPip_AddPipOption.fun = injector::MakeCALL(RVMPIP_ADDPIPOPTION_CALL, RvmPip_AddPipOption_Hook, true).get();
}
