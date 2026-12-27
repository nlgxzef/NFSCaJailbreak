#pragma once

#include "InGameFunctions.h"
#include "eView.h"
#include "VideoSettings.h"

// --- Light flares ([Display] LightFlares) ---
// PC and PS3 give every light flare to XFlareManager::AddFlare and draw them together with the flare shader.
// GVR draws each one as a plain poly with the WorldPrelit scenery effect: twice as bright, with the scenery's fog, and cut hard where it touches the scene.
// It still opens, closes and draws the flare batch of every view, but nothing puts a flare in it.
//
// Flare sizes depend on the view's height (eView::H). PS3 gets it from the width of the view's own render target, 640 for the road reflection.
// PC and GVR use the screen's width for every view, so the higher the resolution, the smaller the flares in the road reflection.
// The player's view always has 360.
#define LIGHTFLARES_RENDER_CALL ADDR(0x6F3BF4)  // eRenderLightFlare: call eViewPlatInterface::Render(ePoly)
#define LIGHTFLARES_VIEW_HEIGHT ADDR(0x6F3497)  // eRenderLightFlare: mov ecx, [eax+10h]; mov eax, [eax+8] (the view's H and ID)
#define ROADREFLECTION_FLARE_WIDTH 640.0f // PS3's road reflection render target
#define ROADREFLECTION_PS3_FLARE_WIDTH 0.4f // PS3's reflected flares are narrower than their lights
#define _Player1Rain ADDR(0xB110CC)             // Rain*, in the player's eView
#define RAIN_ROAD_WETNESS 0x36A0          // float, PS3's gSurfaceReflection
#define _NGFlareManager ADDR(0xB15480)          // XFlareManager (PC: 0xB4CF28)
#define _NumTexturePages ADDR(0xA03734)         // int
#define _TexturePageRanges ADDR(0xA03738)       // TexturePageRange*[4]
#define _NumTexturePageRanges ADDR(0xA03748)    // int[4]
#define EVIEWPLATINFO_VIEWMATRIX 0x100    // bMatrix4
#define TEXTUREINFO_NAMEHASH 0xC          // unsigned int
#define FLARE_TYPE_STREAKS_FIRST 17       // Flares of this type and above leave streaks, and FLARE_TYPE_STREAKS
#define FLARE_TYPE_STREAKS 13

struct FlareVector // bVector3 without its padding
{
	float x, y, z;
};

struct XSpriteVert
{
	FlareVector Position;
	unsigned int Colour; // ARGB
	float U;
	float V;
	float SizeX;
	float SizeY;
	float Angle; // Radians. The shader only turns the flare when it's above 0
	float Streaks;
	float pad;
};
static_assert(sizeof(XSpriteVert) == 44);

struct XSprite
{
	XSpriteVert Vertices[4];
};

struct XFlareManager
{
	void* VertexBuffer;
	void* IndexBuffer;
	int pad08;
	unsigned int MaxSprites; // 128
	unsigned int NumSprites;
	void* Texture; // FLARE_TEXTURE_PAGE
	char Locked;
	XSprite* Sprites; // Only while a batch is open
	char InBatch;
	void* StreakTexture; // STREAKFLARES_I
};
static_assert(offsetof(XFlareManager, Sprites) == 0x1C);
static_assert(offsetof(XFlareManager, StreakTexture) == 0x24);

struct TexturePageRange
{
	float U0;
	float U1;
	float V0;
	float V1;
	int Flags;
	unsigned int NameHash;
	int pad[2];
};
static_assert(sizeof(TexturePageRange) == 32);

struct FlarePoly // ePoly, only the start
{
	bVector4 Vertices[4];
	float UVs[4][2];
	float pad[8];
	unsigned int Colours[4]; // ABGR
};
static_assert(offsetof(FlarePoly, Colours) == 0x80);

inline char*(__cdecl* eGetViewPlatInfo)(int ViewID) = (char*(__cdecl*)(int))ADDR(0x6E8650);

inline injector::hook_back<void(__thiscall*)(eView* View, FlarePoly* Poly, void* Texture, void* LocalWorld, int UsePreviousData, float BoundingRadius)> hb_RenderFlarePoly;

void LightFlares_Install();
