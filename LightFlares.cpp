#include "stdafx.h"
#include "LightFlares.h"
#include "HDReflections.h"
#include "Settings.h"
#include <cmath>

static bool IsRoadReflection(eView* View)
{
	return View->ID == EVIEW_PLAYER1_REFLECTION || View->ID == EVIEW_PLAYER2_REFLECTION;
}

// CalculateH on PS3, for the road reflection
static float __fastcall GetFlareViewHeight(eView* View)
{
	int Width = *(int*)_BackBufferWidth;
	return IsRoadReflection(View) && Width > 0 ? View->H * ROADREFLECTION_FLARE_WIDTH / Width : View->H;
}

// 0x6F3497: in eax = the view, out ecx = its height, eax = its ID
static void __declspec(naked) FlareViewHeight_Hook()
{
	__asm
	{
		push eax
		sub esp, 4
		mov ecx, eax
		call GetFlareViewHeight
		fstp dword ptr [esp]
		pop ecx
		pop eax
		mov eax, [eax + 8]
		ret
	}
}

// XFlareManager::ModifyFlareForReflection, only on PS3: a narrower flare in two halves that meet in the middle of the picture.
// The upper one is twice as long, and both get shorter as the road dries.
static void SplitFlareForReflection(XSprite* Lower, XSprite* Upper, float Size)
{
	BYTE* Rain = *(BYTE**)_Player1Rain;
	float Length = Rain ? Size * *(float*)(Rain + RAIN_ROAD_WETNESS) : 0.0f;
	float Middle = (Lower->Vertices[0].V + Lower->Vertices[2].V) * 0.5f;

	for (int i = 0; i < 4; i++) Lower->Vertices[i].SizeX *= ROADREFLECTION_PS3_FLARE_WIDTH;
	*Upper = *Lower;
	for (int i = 0; i < 4; i++)
	{
		bool IsTop = i < 2;
		Lower->Vertices[i].SizeY = IsTop ? 0.0f : -Length;
		Upper->Vertices[i].SizeY = IsTop ? Length * 2.0f : 0.0f;
		(IsTop ? Lower : Upper)->Vertices[i].V = Middle;
	}
}

static TexturePageRange* FindTexturePageRange(unsigned int NameHash)
{
	TexturePageRange** Pages = (TexturePageRange**)_TexturePageRanges;
	int* NumRanges = (int*)_NumTexturePageRanges;
	for (int i = 0; i < *(int*)_NumTexturePages; i++)
	{
		for (int j = 0; j < NumRanges[i]; j++)
		{
			if (Pages[i][j].NameHash == NameHash) return &Pages[i][j];
		}
	}
	return nullptr;
}

static FlareVector Cross(const FlareVector& A, const FlareVector& B)
{
	return { A.y * B.z - A.z * B.y, A.z * B.x - A.x * B.z, A.x * B.y - A.y * B.x };
}

static float Dot(const FlareVector& A, const FlareVector& B)
{
	return A.x * B.x + A.y * B.y + A.z * B.z;
}

// What XFlareManager::AddFlare makes on PC, from the poly the game already worked out: its centre, its size and how much it's turned.
// The shader builds the same four corners again from the view matrix.
static bool AddFlare(eView* View, const FlarePoly* Poly, void* Texture, int FlareType)
{
	XFlareManager* Manager = (XFlareManager*)_NGFlareManager;
	if (!Manager->InBatch || !Manager->Sprites) return false;

	TexturePageRange* Range = FindTexturePageRange(*(unsigned int*)((char*)Texture + TEXTUREINFO_NAMEHASH));
	if (!Range) return false;
	if (Manager->NumSprites >= Manager->MaxSprites) return true; // Full: PC leaves the flare out too

	const bVector4* Corners = Poly->Vertices;
	FlareVector Right = { (Corners[1].x - Corners[0].x) * 0.5f, (Corners[1].y - Corners[0].y) * 0.5f, (Corners[1].z - Corners[0].z) * 0.5f };
	FlareVector Up = { (Corners[0].x - Corners[3].x) * 0.5f, (Corners[0].y - Corners[3].y) * 0.5f, (Corners[0].z - Corners[3].z) * 0.5f };

	const float* ViewMatrix = (const float*)(eGetViewPlatInfo(View->ID) + EVIEWPLATINFO_VIEWMATRIX);
	FlareVector AxisX = { ViewMatrix[0], ViewMatrix[4], ViewMatrix[8] };
	FlareVector AxisY = { ViewMatrix[1], ViewMatrix[5], ViewMatrix[9] };
	FlareVector AxisZ = { ViewMatrix[2], ViewMatrix[6], ViewMatrix[10] };

	float Angle = atan2f(Dot(Right, Cross(AxisZ, AxisX)), Dot(Right, AxisX));
	if (Angle < 0.0f) Angle += 6.2831853f;

	FlareVector Side = Cross(AxisZ, AxisY);
	float Cos = cosf(Angle), Sin = sinf(Angle);
	FlareVector TurnedY = { AxisY.x * Cos + Side.x * Sin, AxisY.y * Cos + Side.y * Sin, AxisY.z * Cos + Side.z * Sin };
	float SizeX = sqrtf(Dot(Right, Right));
	float SizeY = Dot(Up, TurnedY);

	float V0 = Range->V0, V1 = Range->V1;
	if (SizeY < 0.0f) // Upside down: turn the picture instead, so the quad still faces the camera
	{
		SizeY = -SizeY;
		std::swap(V0, V1);
	}

	unsigned int Colour = Poly->Colours[0];
	XSpriteVert Vertex = {};
	Vertex.Position.x = (Corners[0].x + Corners[2].x) * 0.5f;
	Vertex.Position.y = (Corners[0].y + Corners[2].y) * 0.5f;
	Vertex.Position.z = (Corners[0].z + Corners[2].z) * 0.5f;
	Vertex.Colour = (Colour & 0xFF00FF00) | ((Colour & 0xFF) << 16) | ((Colour >> 16) & 0xFF);
	Vertex.Angle = Angle;
	Vertex.Streaks = FlareType == FLARE_TYPE_STREAKS || FlareType >= FLARE_TYPE_STREAKS_FIRST ? 1.0f : 0.0f;

	XSprite* Sprite = &Manager->Sprites[Manager->NumSprites++];
	for (int i = 0; i < 4; i++)
	{
		bool IsRight = i == 1 || i == 2, IsTop = i < 2;
		Vertex.U = IsRight ? Range->U1 : Range->U0;
		Vertex.V = IsTop ? V0 : V1;
		Vertex.SizeX = IsRight ? SizeX : -SizeX;
		Vertex.SizeY = IsTop ? SizeY : -SizeY;
		Sprite->Vertices[i] = Vertex;
	}

	if (LightFlares == LIGHTFLARES_PS3 && IsRoadReflection(View) && Manager->NumSprites < Manager->MaxSprites)
		SplitFlareForReflection(Sprite, &Manager->Sprites[Manager->NumSprites++], SizeY);
	return true;
}

static void __fastcall RenderFlarePoly(eView* View, const BYTE* Flare, FlarePoly* Poly, void* Texture, void* LocalWorld, int UsePreviousData, float BoundingRadius)
{
	if (!AddFlare(View, Poly, Texture, Flare[LIGHTFLARE_TYPE])) hb_RenderFlarePoly.fun(View, Poly, Texture, LocalWorld, UsePreviousData, BoundingRadius);
}

// 0x6F3BF4: the flare is eRenderLightFlare's second argument
static void __declspec(naked) RenderFlarePoly_Hook()
{
	__asm
	{
		mov edx, [ebp + 0x0C]
		jmp RenderFlarePoly
	}
}

void LightFlares_Install()
{
	if (LightFlares == LIGHTFLARES_GVR) return;
	hb_RenderFlarePoly.fun = injector::MakeCALL(LIGHTFLARES_RENDER_CALL, RenderFlarePoly_Hook, true).get();
	injector::MakeNOP(LIGHTFLARES_VIEW_HEIGHT, 6, true);
	injector::MakeCALL(LIGHTFLARES_VIEW_HEIGHT, FlareViewHeight_Hook, true);
}
