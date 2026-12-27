#pragma once

#include "Timer.h"
#include "DALIDs.h"
#include "InGameFunctions.h"
#include "FEObject.h"
#include "ResourceFiles.h"
#include "Defines.h"
#include "FEString.h"

// Debug text drawn with the SCREENPRINTF<n> strings of ScreenPrintf.fng (in GlobalB on PC and arcade), which the retail builds never push.
// Positions are FE units from the screen centre (about -320..320 x -240..240).

struct ScreenPrintItem
{
	FEString* pFEString;
	short PosX;
	short PosY;
	float Lifetime; // Seconds, < 0 = unused
};

static_assert(sizeof(ScreenPrintItem) == 12);

#define SCREENPRINTF_ITEM_COUNT 32 // PS3
#define NIS_TEXT_TIMEOUT 250.0f // Milliseconds the NIS text stays after the scene's last update
#define SCREENPRINTF_PACKAGE "ScreenPrintf.fng"
#define SCREENPRINTF_COLOR 0xFFFFFFFF
#define SCREENPRINTF_SHADOW_COLOR 0x80000000

inline FEString*(__cdecl* FE_String_FindString)(const char* PackageName, Hash NameHash) = (FEString*(__cdecl*)(const char*, Hash))ADDR(0x549780); // (0x5A07F0)
inline void(__cdecl* FE_Object_SetTopLeft)(FEObject* Object, float X, float Y) = (void(__cdecl*)(FEObject*, float, float))ADDR(0x540C00); // (0x597580)
inline unsigned int(*bGetTicker)() = (unsigned int(*)())ADDR(0x4541E0);
inline float(__cdecl* bGetTickerDifference)(unsigned int Start, unsigned int End) = (float(__cdecl*)(unsigned int, unsigned int))ADDR(0x454210); // Milliseconds (0x46CEF0)
inline int(__cdecl* bCountFreeMemory)(int Pool) = (int(__cdecl*)(int))ADDR(0x459580); // Free bytes in a pool; PC and arcade grow pool 0 ("Main Pool") with malloc'd chunks, so it only counts what's left in them (0x4750C0)
inline void(*UnloadFrontEndVault)() = (void(*)())ADDR(0x64C310); // (0x6AFDC0)
inline void(__thiscall* AnimDirectory_GetSceneName)(void* AnimDirectory, unsigned int SceneHash, char* Name) = (void(__thiscall*)(void*, unsigned int, char*))ADDR(0x43E730); // (0x44C150)

#define _cFEng ADDR(0xA0B218)                     // cFEng* cFEng::mInstance (PC: 0xA97A78)
#define _FEPackageManager ADDR(0xA0B39C)          // FEPackageManager* FEPackageManager::mInstance
#define _FrameTimingStartTime ADDR(0xA220F0)      // unsigned int (PC: 0xA995B0)
#define _FrameTimingEndTime ADDR(0xA220F4)        // unsigned int (PC: 0xA995B4)
#define _RenderTimingStart ADDR(0xA220E8)         // unsigned int (PC: 0xA995A8)
#define _RenderTimingEnd ADDR(0xA220EC)           // unsigned int (PC: 0xA995AC)
#define _BuildVersionChangelistName ADDR(0xA217D8) // char[128], from BuildVersion.moo (not shipped)
#define _BuildVersionFullName ADDR(0xA20F2C)      // char[32], from BuildVersion.moo (not shipped)
#define _TheTrackStreamer ADDR(0xB38B90)          // TrackStreamer (PC: 0xB70650)
#define _gFastMem ADDR(0xA223D8)                  // FastMem (PC: 0xA99720)
#define _gMoviePlayer ADDR(0xA0B3F8)              // MoviePlayer* (PC: 0xA97BB4)
#define _TheAnimDirectory ADDR(0x9F785C)          // AnimDirectory*
#define _SubTitler ADDR(0xA0B404)                 // SubTitler* (PC: 0xA97BC0)
#define _View1_CameraMoverList ADDR(0xB110A4)     // View::sViews[1].CameraMoverList head, bTList<CameraMover> (PC: 0xB4AFD4)

// FastMem (PS3 symbols, same on PC and arcade)
#define FASTMEM_BYTES 0x114 // mBytes
#define FASTMEM_USED 0x118  // mUsed

// CAnimScene (PS3 symbols, same on PC and arcade)
#define ANIMSCENE_GET_SCENE_HASH 0         // vtable slot (GetSceneHash, UpdateTime passes it to AnimDirectory::GetSceneName)
#define ANIMSCENE_SCENE_DATA 0x10          // mAnimSceneData, its header (+0x10) has the description at +0x18
#define ANIMSCENE_TIME_ELAPSED 0x20        // mTimeElapsed
#define ANIMSCENE_CAMERA_TRACK_NUMBER 0x38 // mCameraTrackNumber
#define ANIMSCENE_IS_PLAYING 7             // vtable slot (UpdateTime checks it first)

// AIPursuit (PS3 symbols; PC and arcade 0xC less than PS3)
#define AIPURSUIT_FORMATION 0xDC             // mFormation, PursuitFormation*
#define AIPURSUIT_CURRENT_PURSUIT_LEVEL 0xF4 // mCurrentPursuitLevel
#define AIPURSUIT_ACTIVE_FORMATION 0x11C     // mActiveFormation, FormationType
#define AIPURSUIT_PURSUIT_STATUS 0x298       // mPursuitStatus, ePursuitStatus
#define PS_COOL_DOWN 2

// FEPackageData (PS3 symbols, the fields FEPackageManager::SetPermanent and SetUseIdleList set on PC)
#define FEPACKAGEDATA_IS_PERMANENT 0x24     // short
#define FEPACKAGEDATA_USE_IDLE_LIST 0x26    // short (PS3: IsVisible)

// PS3 overloads: no duration = one frame, no color = white
int ScreenPrintf(int X, int Y, float Duration, unsigned int Color, const char* Format, ...);
int ScreenPrintf(int X, int Y, unsigned int Color, const char* Format, ...);
int ScreenPrintf(int X, int Y, float Duration, const char* Format, ...);
int ScreenPrintf(int X, int Y, const char* Format, ...);
int ScreenShadowPrintf(int X, int Y, const char* Format, ...);
int ScreenShadowPrintfNoWidescreenMove(int X, int Y, const char* Format, ...);
void CancelScreenPrintf(int X, int Y);

inline injector::hook_back<decltype(UnloadFrontEndVault)> hb_InitializeEverything_UnloadFrontEndVault;
void InitializeEverything_UnloadFrontEndVault_Hook();
void Main_DisplayFrame_DisplayDebugScreenPrints();

// RealFontOld::Font, the data of a font
struct RealFontOldFont
{
	char Signature[4]; // FNTF or FntF
	unsigned int Size;
	unsigned short Version;
	unsigned short NumGlyphs;
	int Flags; // REALFONT_LARGE_GLYPHS
	char CenterX;
	char CenterY;
	BYTE Ascent;
	BYTE Descent;
	int GlyphTable; // From the start of this
	int KernTable;
	int Shape;
	int States[24];
};

#define REALFONT_LARGE_GLYPHS 0x40000 // Otherwise glyphs have only their first 12 bytes
#define REALFONT_SMALL_GLYPH_SIZE 12

// RealFontOld::Glyph
struct RealFontOldGlyph
{
	unsigned short Unicode;
	BYTE Width;
	BYTE Height;
	unsigned short U; // Position in the texture, in texels
	unsigned short V;
	char AdvanceY;
	char OffsetX;
	char OffsetY;
	BYTE NumKern;
	unsigned short KernIndex;
	short AdvanceX;
};

#define _FEngFonts ADDR(0xA0B498) // FEngFont list head (Next, Prev)
inline void*(__cdecl* GetTextureInfo)(unsigned int TextureHash, int ReturnDefault, int IncludeUnloaded) = (void*(__cdecl*)(unsigned int, int, int))ADDR(0x514FA0);
#define FERENDEROBJECT_TEXTURE_INFO 0x14    // TextureInfo*, set when the render object is made (0x53B110) and kept when the string is rebuilt

struct AttribInstance;

// Vehicle, surface and collision (ProStreet DebugVehicleSelection::DebugDisplay; PS3 Carbon has the function without its prints)
inline bool(__cdecl* DynamicSurface_Query)(const float* Position, AttribInstance* Surface) = (bool(__cdecl*)(const float*, AttribInstance*))ADDR(0x78C120); // UMath::Vector3, SimSurface (PS3 symbols)
#define _LocalPlayer2_CollisionListener_vtable ADDR(0x94C300) // The same listener in a player class derived from LocalPlayer (PC: 0x9EC8B8)
#define _OnlineLocalPlayer_CollisionListener_vtable ADDR(0x94C4A8) // OnlineLocalPlayer's (PC: 0x9ECA58)
#define SIMSURFACE_COLLECTION_NAME 0xCC     // Text, Attrib::Gen::simsurface layout (PS3 symbols; STICK at 0xF8 is read at 0x67DE53 like PS3)

// Sim::Collision::Info (PS3 symbols, 0x80 bytes)
#define COLLISIONINFO_OBJA_SURFACE 0x0C     // const Attrib::Collection*
#define COLLISIONINFO_FLAGS 0x1C            // type is the low 3 bits on PC and arcade
#define COLLISIONINFO_OBJA 0x3C             // HSIMABLE
#define COLLISIONINFO_OBJB 0x4C             // HSIMABLE
#define COLLISIONINFO_OBJB_SURFACE 0x7C     // const Attrib::Collection*
#define COLLISIONTYPE_OBJECT 1              // Sim::Collision::Info::CollisionType
#define COLLISIONTYPE_WORLD 2
#define COLLISIONTYPE_GROUND 3

extern ScreenPrintItem ScreenPrintItemTable[SCREENPRINTF_ITEM_COUNT];

extern unsigned int LastResetTicker;

void SetObjectVisibility(FEObject* Object, bool Visible);

// The NIS text of the last CAnimScene::UpdateTime. The scenes update with the simulation, not with every drawn frame, and text without
// a duration lasts one drawn frame: printed from UpdateTime like PS3, it flickered. So it's kept here and printed every frame (NISPrintf).
struct NISTextInfo
{
	char Time[64];
	char Scene[160];
	char CameraTrack[64];
	char Description[256];
	unsigned int Ticker; // When it was updated, 0 = never
};
extern NISTextInfo NISText;
