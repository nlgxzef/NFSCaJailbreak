#include "stdafx.h"
#include "FELayout.h"
#include "VideoSettings.h"
#include "UserProfile.h"
#include "Settings.h"

void GetScreenAdjustment(float* Scale, float* OffsetX, float* OffsetY)
{
	*Scale = 1.0f;
	*OffsetX = 0.0f;
	*OffsetY = 0.0f;

	UserProfile* Profile = GetUserProfile(0);
	if (!Profile) return;

	VideoSettings& Video = Profile->mOptionsSettings.TheVideoSettings;
	*Scale = Video.FEScale;
	*OffsetX = Video.ScreenOffsetX;
	*OffsetY = Video.ScreenOffsetY;

	if (!(*Scale >= SCREEN_SCALE_MIN && *Scale <= SCREEN_SCALE_MAX)) *Scale = 1.0f; // Also catches NaN
	if (!(*OffsetX >= SCREEN_OFFSET_MIN && *OffsetX <= SCREEN_OFFSET_MAX)) *OffsetX = 0.0f;
	if (!(*OffsetY >= SCREEN_OFFSET_MIN && *OffsetY <= SCREEN_OFFSET_MAX)) *OffsetY = 0.0f;
}

// Returns false when the FE is drawn as it is
bool GetFELayout(FELayout* Layout)
{
	float Scale, OffsetX, OffsetY;
	GetScreenAdjustment(&Scale, &OffsetX, &OffsetY);

	// Wider than 4:3 with FixHUD: 4:3 in the middle. Narrower than 4:3: 4:3 in the middle too (letterbox) instead of squished.
	float AspectScaleX = 1.0f, AspectScaleY = 1.0f;
	int Width = *(int*)_BackBufferWidth;
	int Height = *(int*)_BackBufferHeight;
	if (Width > 0 && Height > 0)
	{
		float Aspect = (float)Width / (float)Height;
		if (Aspect > 4.0f / 3.0f && IsHUDFixed()) AspectScaleX = (4.0f / 3.0f) / Aspect;
		else if (Aspect < 4.0f / 3.0f) AspectScaleY = Aspect / (4.0f / 3.0f);
	}

	Layout->ScaleX = AspectScaleX * Scale;
	Layout->ScaleY = AspectScaleY * Scale;
	Layout->OffsetX = OffsetX * FE_WIDTH;
	Layout->OffsetY = OffsetY * FE_HEIGHT;

	return Layout->ScaleX != 1.0f || Layout->ScaleY != 1.0f || Layout->OffsetX != 0.0f || Layout->OffsetY != 0.0f;
}

// 0x6CCD0B, 0x6CD00B (GVR loading screen and its loading bar, D3DXMatrixPerspectiveFovLH)
// The first loading screen isn't an FE package, GVR draws it with its own square projection stretched to the screen. Apply the FE layout to it too.
float* __stdcall GVRLoadingScreen_PerspectiveFov_Hook(float* Matrix, float FovY, float Aspect, float NearZ, float FarZ)
{
	hb_GVRLoadingScreen_PerspectiveFov.fun(Matrix, FovY, Aspect, NearZ, FarZ);

	FELayout Layout;
	if (!GetFELayout(&Layout)) return Matrix;

	// Row vectors: clip X is column 0, clip Y column 1, W column 3. FE Y goes down, clip Y up.
	float OffsetX = Layout.OffsetX / (FE_WIDTH / 2);
	float OffsetY = -Layout.OffsetY / (FE_HEIGHT / 2);
	for (int Row = 0; Row < 4; Row++)
	{
		float* M = Matrix + Row * 4;
		M[0] = M[0] * Layout.ScaleX + M[3] * OffsetX;
		M[1] = M[1] * Layout.ScaleY + M[3] * OffsetY;
	}
	return Matrix;
}

void ApplyFELayoutToPoint(float* X, float* Y, FELayout& Layout)
{
	*X = FE_WIDTH / 2 + (*X - FE_WIDTH / 2) * Layout.ScaleX + Layout.OffsetX;
	*Y = FE_HEIGHT / 2 + (*Y - FE_HEIGHT / 2) * Layout.ScaleY + Layout.OffsetY;
}

// [Display] FullScreenBackgrounds: the FNGs' black backgrounds and fades (BasePoly tinted black: FADE_TO_BLACK, MASTER_FADER, the loading screens'
// BASEPOLY) are 1200 to 1400 units wide, so with the FE kept 4:3 they end before the edges of screens wider than 2.5:1 (and before the top and bottom
// with screen scale or narrow screens). A dark polygon covering the whole 640x480 FE area's width (or height) is stretched to the screen's edges (1), or drawn transparent (2).
static bool IsDarkFEPoly(float* Poly)
{
	BYTE* Colors = (BYTE*)Poly + FEPOLY_COLORS;
	for (int i = 0; i < FEPOLY_VERTEX_COUNT * 4; i++)
	{
		if (i % 4 != 3 && Colors[i] > FEPOLY_DARK_COLOR) return false; // Alpha (the 4th) can be anything
	}
	return true;
}

static void GetFEPolyBounds(float* Poly, int Axis, float* Min, float* Max)
{
	*Min = *Max = Poly[Axis];
	for (int i = 1; i < FEPOLY_VERTEX_COUNT; i++)
	{
		float Value = Poly[i * FEPOLY_VERTEX_SIZE + Axis];
		*Min = min(*Min, Value);
		*Max = max(*Max, Value);
	}
}

// Moves the vertices at the polygon's edges on this axis out to the screen's edges (0 to Size), after the FE layout
static void StretchFEPolyToScreen(float* Poly, int Axis, float Size)
{
	float Min, Max;
	GetFEPolyBounds(Poly, Axis, &Min, &Max);
	for (int i = 0; i < FEPOLY_VERTEX_COUNT; i++)
	{
		float* Value = Poly + i * FEPOLY_VERTEX_SIZE + Axis;
		if (*Value == Min) *Value = min(Min, 0.0f);
		else if (*Value == Max) *Value = max(Max, Size);
	}
}

// 0x52FE41 (FE mouse cursor), 0x6C525F, 0x6D235A (FE polygons, also used by the HUD), call to 0x6CD720 (draw FE polygon)
// It maps 640x480 FE positions to the whole screen. Move the vertices for the FE layout while it draws.
int __cdecl DrawFEPoly_Hook(float* Poly, void* Texture, int Flags)
{
	FELayout Layout;
	if (!Poly || !GetFELayout(&Layout)) return hb_DrawFEPoly.fun(Poly, Texture, Flags);

	// Before the layout: does it cover the FE area's whole width or height?
	bool StretchX = false, StretchY = false;
	if (FullScreenBackgrounds && IsDarkFEPoly(Poly))
	{
		float Min, Max;
		float MinY, MaxY;
		GetFEPolyBounds(Poly, 0, &Min, &Max);
		GetFEPolyBounds(Poly, 1, &MinY, &MaxY);
		if (Max - Min >= FEPOLY_BACKGROUND_MIN_SIZE && MaxY - MinY >= FEPOLY_BACKGROUND_MIN_SIZE) // Big enough to be a background
		{
			StretchX = Min <= 0.0f && Max >= FE_WIDTH;
			StretchY = MinY <= 0.0f && MaxY >= FE_HEIGHT;
		}
	}

	float Original[FEPOLY_VERTEX_COUNT][2];
	for (int i = 0; i < FEPOLY_VERTEX_COUNT; i++)
	{
		float* Vertex = Poly + i * FEPOLY_VERTEX_SIZE;
		Original[i][0] = Vertex[0];
		Original[i][1] = Vertex[1];
		Vertex[0] = FE_WIDTH / 2 + (Vertex[0] - FE_WIDTH / 2) * Layout.ScaleX + Layout.OffsetX;
		Vertex[1] = FE_HEIGHT / 2 + (Vertex[1] - FE_HEIGHT / 2) * Layout.ScaleY + Layout.OffsetY;
	}
	// FullScreenBackgrounds = 2: the same polygons are drawn completely transparent instead
	BYTE* Colors = (BYTE*)Poly + FEPOLY_COLORS;
	BYTE Alphas[FEPOLY_VERTEX_COUNT] = {};
	bool Transparent = (StretchX || StretchY) && FullScreenBackgrounds == FULLSCREENBACKGROUNDS_TRANSPARENT;
	if (Transparent)
	{
		for (int i = 0; i < FEPOLY_VERTEX_COUNT; i++)
		{
			Alphas[i] = Colors[i * 4 + 3];
			Colors[i * 4 + 3] = 0;
		}
	}
	else
	{
		if (StretchX) StretchFEPolyToScreen(Poly, 0, FE_WIDTH);
		if (StretchY) StretchFEPolyToScreen(Poly, 1, FE_HEIGHT);
	}

	int Result = hb_DrawFEPoly.fun(Poly, Texture, Flags);

	if (Transparent)
	{
		for (int i = 0; i < FEPOLY_VERTEX_COUNT; i++) Colors[i * 4 + 3] = Alphas[i];
	}

	for (int i = 0; i < FEPOLY_VERTEX_COUNT; i++)
	{
		float* Vertex = Poly + i * FEPOLY_VERTEX_SIZE;
		Vertex[0] = Original[i][0];
		Vertex[1] = Original[i][1];
	}

	return Result;
}

// 0x6DDC00 (mouse, update position)
// Map the cursor to FE units through the FE layout. GVR used the window rectangle (title bar guessed as 24 pixels) for the position.
int __fastcall Mouse_UpdatePosition_Hook(Mouse* Cursor)
{
	Cursor->LastX = Cursor->X;
	Cursor->LastY = Cursor->Y;

	HWND Window = *(HWND*)_hWnd;
	POINT Point = {};
	GetCursorPos(&Point);
	if (Window) ScreenToClient(Window, &Point);
	RECT Client = GetPresentRect(Window); // Without the black bars
	Point.x -= Client.left;
	Point.y -= Client.top;

	int ClientWidth = Client.right - Client.left;
	int ClientHeight = Client.bottom - Client.top;
	if (ClientWidth > 0 && ClientHeight > 0)
	{
		float X = Point.x * FE_WIDTH / ClientWidth;
		float Y = Point.y * FE_HEIGHT / ClientHeight;

		FELayout Layout;
		if (GetFELayout(&Layout))
		{
			X = FE_WIDTH / 2 + (X - FE_WIDTH / 2 - Layout.OffsetX) / Layout.ScaleX;
			Y = FE_HEIGHT / 2 + (Y - FE_HEIGHT / 2 - Layout.OffsetY) / Layout.ScaleY;
		}

		Cursor->X = (int)floorf(X);
		Cursor->Y = (int)floorf(Y);
	}
	else
	{
		Cursor->X = 0;
		Cursor->Y = 0;
	}

	Cursor->DeltaX = Cursor->X - Cursor->LastX;
	Cursor->DeltaY = Cursor->Y - Cursor->LastY;
	return Cursor->DeltaY;
}

// How much narrower an on-screen raindrop should be: 1 without FixHUD or on 4:3 and narrower screens
static float GetRainDropScaleX()
{
	int Width = *(int*)_BackBufferWidth;
	int Height = *(int*)_BackBufferHeight;
	if (Width <= 0 || Height <= 0 || !IsHUDFixed()) return 1.0f;
	float Aspect = (float)Width / (float)Height;
	return Aspect > 4.0f / 3.0f ? (4.0f / 3.0f) / Aspect : 1.0f;
}

// 0x6D284F (eDoRainDrop, ID3DXEffect::SetVector): the screen area a drop refracts, x - size / 4, y + size / 4, size, -size
HRESULT __stdcall RainDrop_SetVector_Hook(void* Effect, void* Handle, float* Vector)
{
	float ScaleX = GetRainDropScaleX();
	if (Vector && ScaleX != 1.0f)
	{
		Vector[0] += RAINDROP_REFRACTION_OFFSET * Vector[2] * (1.0f - ScaleX);
		Vector[2] *= ScaleX;
	}
	auto SetVector = (HRESULT(__stdcall*)(void*, void*, float*))(*(void***)Effect)[0x88 / 4];
	return SetVector(Effect, Handle, Vector);
}

// 0x6D2922 (eDoRainDrop, IDirect3DDevice9::DrawPrimitiveUP): the drop quad, a triangle strip from its left edge
HRESULT __stdcall RainDrop_DrawPrimitiveUP_Hook(void* Device, int PrimitiveType, unsigned int PrimitiveCount, float* Vertices, unsigned int Stride)
{
	float ScaleX = GetRainDropScaleX();
	if (Vertices && ScaleX != 1.0f && Stride == RAINDROP_VERTEX_SIZE * sizeof(float))
	{
		float Left = Vertices[0];
		for (unsigned int i = 0; i < PrimitiveCount + 2; i++)
		{
			float* X = Vertices + i * RAINDROP_VERTEX_SIZE;
			*X = Left + (*X - Left) * ScaleX;
		}
	}
	auto DrawPrimitiveUP = (HRESULT(__stdcall*)(void*, int, unsigned int, float*, unsigned int))(*(void***)Device)[0x14C / 4];
	return DrawPrimitiveUP(Device, PrimitiveType, PrimitiveCount, Vertices, Stride);
}

// 0x7639D4 (AutoSculptRender::RenderEdgeLists): the Autosculpt highlight glow is placed on the car's projected screen position,
// so it keeps the whole screen instead of the FE layout (DrawFEPolyNoMask would take it through DrawFEPoly_Hook)
int __stdcall AutoSculptRender_DrawFEPolyNoMask_Hook(float* Poly, void* Texture, int Flags)
{
	return DrawFEPoly(Poly, Texture, Flags);
}
