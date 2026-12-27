#pragma once

#include "InGameFunctions.h"

// --- FE layout: widescreen, screen scale and position (DAL 5054, 5001, 5002, 5003) ---

// The FE and the HUD are laid out on 640x480 and stretched to the screen. With FixHUD, keep them 4:3 in the middle
// of the screen (with the widescreen option, the widescreen HUD scripts move the HUD to the sides), like consoles. On screens narrower than 4:3, keep them 4:3 with space at the top and bottom. Screen scale and position (overscan, consoles keep
// them in the profile but nothing uses them) shrink and move the FE and the HUD only, the 3D view keeps the whole screen.
#define SCREEN_SCALE_MIN 0.75f

#define SCREEN_SCALE_MAX 1.0f
#define SCREEN_OFFSET_MIN -0.1f // Part of the screen size
#define SCREEN_OFFSET_MAX 0.1f
#define FE_WIDTH 640.0f
#define FE_HEIGHT 480.0f

struct FELayout
{
	float ScaleX, ScaleY;
	float OffsetX, OffsetY; // FE units
};

void GetScreenAdjustment(float* Scale, float* OffsetX, float* OffsetY);
bool GetFELayout(FELayout* Layout);
inline injector::hook_back<decltype(D3DXMatrixPerspectiveFovLH)> hb_GVRLoadingScreen_PerspectiveFov;
float* __stdcall GVRLoadingScreen_PerspectiveFov_Hook(float* Matrix, float FovY, float Aspect, float NearZ, float FarZ);
void ApplyFELayoutToPoint(float* X, float* Y, FELayout& Layout);
#define FEPOLY_VERTEX_COUNT 4
#define FEPOLY_VERTEX_SIZE 4 // floats (x, y, z, w)
#define FEPOLY_COLORS 128 // Byte offset of the 4 vertex colours (R, G, B, A each, DrawFEPoly 0x6CD720)
#define FEPOLY_DARK_COLOR 16 // [Display] FullScreenBackgrounds: highest R, G and B of a background
#define FEPOLY_BACKGROUND_MIN_SIZE 128.0f // ... and its smallest width and height in FE units (thin bars and small boxes stay as they are)
inline injector::hook_back<decltype(DrawFEPoly)> hb_DrawFEPoly;
int __cdecl DrawFEPoly_Hook(float* Poly, void* Texture, int Flags);
#define AUTOSCULPTRENDER_RENDEREDGELISTS_DRAWFEPOLY ADDR(0x7639D4) // AutoSculptRender::RenderEdgeLists: DrawFEPolyNoMask (0x6C5250, __stdcall) for the highlight glow
int __stdcall AutoSculptRender_DrawFEPolyNoMask_Hook(float* Poly, void* Texture, int Flags);
// GVR's mouse (0xAE7B50), no symbols. Positions in FE units.
struct Mouse
{
	int Unknown0;
	int X;
	int Y;
	int LastX;
	int LastY;
	int DeltaX;
	int DeltaY;
};

inline injector::hook_back<int(__thiscall*)(Mouse* Cursor)> hb_Mouse_UpdatePosition;
int __fastcall Mouse_UpdatePosition_Hook(Mouse* Cursor);

// On-screen raindrops (eDoRainDrop 0x6D2690, PC: 0x722CB0): each drop is a square in clip space, made for 4:3, so it stretches sideways on a wider screen.
// Like the HUD (FixHUD), narrow the quad and its refraction area to the 4:3 shape.
#define RAINDROP_VERTEX_SIZE 6 // floats (x, y, z, colour, u, v), stride 0x18
#define RAINDROP_REFRACTION_OFFSET 0.25f // eDoRainDrop: the refraction area starts a quarter of the drop size left of it
HRESULT __stdcall RainDrop_SetVector_Hook(void* Effect, void* Handle, float* Vector); // 0x6D284F, ID3DXEffect::SetVector (vtable 0x88)
HRESULT __stdcall RainDrop_DrawPrimitiveUP_Hook(void* Device, int PrimitiveType, unsigned int PrimitiveCount, float* Vertices, unsigned int Stride); // 0x6D2922, IDirect3DDevice9::DrawPrimitiveUP (vtable 0x14C)
