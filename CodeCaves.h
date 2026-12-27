#pragma once

#include "InGameFunctions.h"
#include "Defines.h"

void FEEnvMapFaceLoadedCodeCave();

// [Fixes] CollisionSweepNaNFix: the sweep and prune pair search walks from a body's start point to its end point in a list sorted by position.
// A body with a NaN position isn't sorted, so its end can come before its start and the walk reaches the end of the list (esi = NULL, read of 0x10).
// Both copies are the same code: mov eax, [esi+10h]; cmp esi, eax (5 bytes), the walk's exit is at +0x9A.
#define COLLISIONSWEEP_RIGIDBODY ADDR(0x6BEE50) // 0x6BEDE0, rigid bodies
#define COLLISIONSWEEP_AI ADDR(0x428510) // 0x4284A0, AI avoidables
void CollisionSweep_RigidBodyCodeCave();
void CollisionSweep_AICodeCave();
inline injector::hook_back<char*(*)()> hb_GetPlayerName;
char* GetPlayerName_Hook();

// GVR binds Lua's Game.DriftResetScore to an empty function (push at 0x61BB2C), so DriftScoring::Reset only runs in its ctor at startup:
// the AI drifters are never redrawn and the player keeps the name it had before the profile loaded ("Player"). PC: Game_DriftResetScore (0x64C080).
#define LUA_GAME_DRIFTRESETSCORE_PUSH ADDR(0x61BB2C)
// Game.PrecalculateDriftOpponentScores (0x601F50, Game_PrecalculateDriftOpponentScores 0x655CB0): the AI drifters' scores
#define LUA_GAME_PRECALCULATEDRIFTOPPONENTSCORES_PUSH ADDR(0x61BB68)
#define LUA_GAME_PRECALCULATEDRIFTOPPONENTSCORES ADDR(0x601F50)
inline injector::hook_back<decltype(CloseEverything)> hb_CloseEverything;
void CloseEverything_Hook();
inline injector::hook_back<decltype(D3DReset_ReleaseResources)> hb_D3DReset_ReleaseResources;
void D3DReset_ReleaseResources_Hook();
extern const DWORD GvrRaceScriptTriggerBlock[8];
// Lua 5.0 function prototype (PS3 symbols, same layout on PC and Arcade)
struct Proto
{
	void* next; // GCObject*
	BYTE tt;
	BYTE marked;
	void* k; // TObject*
	DWORD* code; // Instruction*
	Proto** p;
	int* lineinfo;
	void* locvars; // LocVar*
	void** upvalues; // TString**
	void* source; // TString*
	int sizeupvalues;
	int sizek;
	int sizecode;
	int sizelineinfo;
	int sizep;
	int sizelocvars;
	int lineDefined;
	void* gclist; // GCObject*
	BYTE nups;
	BYTE numparams;
	BYTE is_vararg;
	BYTE maxstacksize;
};

static_assert(offsetof(Proto, code) == 0xC);
static_assert(offsetof(Proto, sizecode) == 0x2C);
static_assert(sizeof(Proto) == 0x48);

inline Proto*(*Lua_LoadFunction)(void* LoadState, void* Source) = (Proto*(*)(void*, void*))ADDR(0x613530); // luaU_undump LoadFunction

inline injector::hook_back<decltype(Lua_LoadFunction)> hb_Lua_LoadFunction;
Proto* Lua_LoadFunction_Hook(void* LoadState, void* Source);

// --- Motion cabinet HUD offsets (motionUI.txt) ---

// GVR's cFEngRender::RenderObject opens and reads motionUI.txt ("pinch in" X and Y for motion cabinets) for every FE object it draws,
// which makes screens with many objects (world map) very slow. Read it once and use the values as the defaults.
#define MOTIONUI_DEFAULT_X 32.0f

#define MOTIONUI_DEFAULT_Y 18.0f
#define MOTIONUI_MAX 2000.0f
void ReadMotionUISettings(float* X, float* Y);

#define GVR_LOADCAROVERRIDES ADDR(0x686F90)
#define _GvrPresetCarArg ADDR(0xB483BA) // bool: a preset car on the command line (name at 0xB48935)
#define _GvrCarArg ADDR(0xB48382) // bool: -car on the command line (name at 0xB483F5)
void* __cdecl GvrLoadCarOverrides_Hook(int CarType, char IsPlayer, char UseCarType, char a4);

// GvrLoadCarOverrides' line parser (0x680DD0, cdecl char* Line) for each caroverride*.ini line. DisableCarOverrideIni 2 skips car_override
// (every car gets the DB9's attributes, the arcade handling is built over them), 3 keeps only it.
#define GVR_CAROVERRIDE_PARSELINE_CALL ADDR(0x6871C1)
#define GVR_CAROVERRIDE_PARSELINE ADDR(0x680DD0)
void __cdecl GvrCarOverride_ParseLine_Hook(char* Line);

// GvrLoadCarOverrides also sets the defaults of these values, which have no initial value in the exe: PC's constants.
// The collision code (0x6A23D0, 0x6A2A00) divides a car's moment scale by EndOfRaceMultiplier after the player finished and by NosMultiplier while
// the player uses NOS, so without the loader (DisableCarOverrideIni 1) they were 0: infinite moments and NaN cars. The steer reduction after a hit was off too.
struct GvrCarOverrideValues
{
	float EndOfRaceMultiplier;
	float NosMultiplier;
	float SteerReductionDuration;
	float SteerReductionData[4][2]; // x, y
};
#define _GvrCarOverrideValues ADDR(0xA64B80)
#define GVR_NUMCOLLISIONOVERRIDES 27 // Rigid body keys (ground_friction_s...), a bool each if an ini sets it
#define _GvrCollisionOverrideSetPlayer ADDR(0xA627B8) // (0x67D0C0)
#define _GvrCollisionOverrideSetAI ADDR(0xA62840)
#define _GvrCollisionOverrideSetBoss ADDR(0xA628C8) // Cars made with the loader's a4
inline void(__cdecl* Gvr_InitFinishedCollisionValues)() = (void(__cdecl*)())ADDR(0x67D1C0); // Moment and elasticity scales used after the player finished, only the loader calls it
#define GVR_ISPLAYERFINISHED ADDR(0x640130) // cdecl bool()
#define _GvrPlayerUsingNos ADDR(0xA220BD) // bool, AIVehicleHuman_FetchInput (0x640150)
void GvrCarOverrides_Reset(); // The state GvrLoadCarOverrides starts from, for when it's skipped
