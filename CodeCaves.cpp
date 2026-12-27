#include "stdafx.h"
#include "CodeCaves.h"
#include "Settings.h"
#include "ArcadeCareer.h"
#include "DebugLog.h"
#include "DALManager.h"

enum : DWORD { ASM_A78C88 = ADDR(0xA78C88), ASM_6C5BA7 = ADDR(0x6C5BA7), ASM_6C5C6A = ADDR(0x6C5C6A) };
// 0x6C5B9A (FE environment map face loaded callback)
// Arcade build never creates the FE environment cube texture, so don't copy the faces into it.
void __declspec(naked) FEEnvMapFaceLoadedCodeCave()
{
	_asm
	{
		cmp al, 6
		mov byte ptr ds : [ASM_A78C88], al
		jb caveexit
		cmp dword ptr ds : [_FEEnvMapCubeTexture], 0
		je caveexit
		push ASM_6C5BA7
		retn

		caveexit :
			push ASM_6C5C6A
			retn
	}
}

// 0x6405B0 (GVR player name: "PLAYER <cab number>" or "NEED CAB NUM")
// Used for the player racer name and HUD labels. Use the profile name like PC (GRaceStatus::AddSimablePlayer), or [HUD] PlayerName.
char* GetPlayerName_Hook()
{
	static char Name[32];

	if (!CustomPlayerName.empty())
		sprintf_s(Name, "%s", CustomPlayerName.c_str());
	else if (!DALManager_GetString((void*)_gTheDALManager, DAL_CAREER_PROFILE_NAME, Name, sizeof(Name), -1, -1, -1) || !Name[0])
		sprintf_s(Name, "%s", GetLocalizedString(0x393CA814)); // Default player name

	return Name;
}


// 0x657A9D (main, call CloseEverything)
// After CloseEverything, the game's static destructors free objects from slot pools that are already deleted and crash at exit.
// Flush open files, then leave without running them (same as GVR's dongle error bail out with _exit).
void CloseEverything_Hook()
{
	hb_CloseEverything.fun();

	HMODULE CRT = GetModuleHandleA("msvcr71.dll");
	if (!CRT) return;

	auto CRT_flushall = (int(__cdecl*)())GetProcAddress(CRT, "_flushall");
	auto CRT_exit = (void(__cdecl*)(int))GetProcAddress(CRT, "_exit");
	if (CRT_flushall) CRT_flushall();
	if (CRT_exit) CRT_exit(0);
}

// 0x6D9633 (D3D device reset, first call of the D3DPOOL_DEFAULT resource release list)
// The GVR loading bar vertex buffer is D3DPOOL_DEFAULT, but GVR never added it to the release list and only frees it after race loading.
// After alt+tab in the front end, IDirect3DDevice9::Reset fails with D3DERR_INVALIDCALL forever, rendering stays off
// and model loading crashes on NULL index buffers. Release it with the others, the next GVR loading screen creates it again.
void D3DReset_ReleaseResources_Hook()
{
	GVRLoadingBar_Release();
	hb_D3DReset_ReleaseResources.fun();
}

// 0x612405, 0x61362A (luaU_undump, LoadFunction)
// GVR inserted a block at the start of the race script trigger handler which sends every trigger to its own checkpoint system
// and skips EA's goal list (checkpoints, finish line, laps, race finish). Jump over it so EA's code runs, like PC.
const DWORD GvrRaceScriptTriggerBlock[8] =
{
	ADDR(0x007D0197), // LE 0 0.0 RacerIndex
	0x00800154, // JMP +6
	0x07000185, // GETGLOBAL Game
	0x0703C586, // GETTABLE NotifyCheckpointReached
	0x0800BF06, // GETTABLE Element
	0x0900BF86, // GETTABLE Sender
	0x07018059, // CALL
	0x0000801B, // RETURN
};

Proto* Lua_LoadFunction_Hook(void* LoadState, void* Source)
{
	Proto* Function = hb_Lua_LoadFunction.fun(LoadState, Source);
	if (!Function) return Function;

	DWORD* Code = Function->code;
	int SizeCode = Function->sizecode;
	for (int i = 0; i + 8 <= SizeCode; i++)
	{
		if (!memcmp(Code + i, GvrRaceScriptTriggerBlock, sizeof(GvrRaceScriptTriggerBlock)))
		{
			Code[i] = 0x00800194; // JMP +7
			break;
		}
	}

	return Function;
}

void ReadMotionUISettings(float* X, float* Y)
{
	*X = MOTIONUI_DEFAULT_X;
	*Y = MOTIONUI_DEFAULT_Y;

	FILE* File = fopen("motionUI.txt", "rt");
	if (!File) return;

	float ReadX = -1.0f, ReadY = -1.0f;
	fscanf(File, "%f %f", &ReadX, &ReadY);
	if (ReadX >= 0.0f && ReadX <= MOTIONUI_MAX) *X = ReadX;
	if (ReadY >= 0.0f && ReadY <= MOTIONUI_MAX) *Y = ReadY;
	fclose(File);
}

void* __cdecl GvrLoadCarOverrides_Hook(int CarType, char IsPlayer, char UseCarType, char a4)
{
	if (IsPlayer && !UseCarType && !*(bool*)_GvrPresetCarArg && !*(bool*)_GvrCarArg) UseCarType = 1;
	return ((void*(__cdecl*)(int, char, char, char))GVR_LOADCAROVERRIDES)(CarType, IsPlayer, UseCarType, a4);
}

void GvrCarOverrides_Reset()
{
	*(GvrCarOverrideValues*)_GvrCarOverrideValues = { 1.0f, 1.0f, 1.0f, { { 0.0f, 0.2f }, { 0.2f, 0.5f }, { 0.5f, 0.7f }, { 0.7f, 1.0f } } };
	Gvr_InitFinishedCollisionValues();
	memset((void*)_GvrCollisionOverrideSetPlayer, 0, GVR_NUMCOLLISIONOVERRIDES);
	memset((void*)_GvrCollisionOverrideSetAI, 0, GVR_NUMCOLLISIONOVERRIDES);
	memset((void*)_GvrCollisionOverrideSetBoss, 0, GVR_NUMCOLLISIONOVERRIDES);
}

void __cdecl GvrCarOverride_ParseLine_Hook(char* Line)
{
	int Mode = ArcadeCareer::GetCarOverrideMode();
	if (Line && (Mode == CAROVERRIDE_NO_CAR || Mode == CAROVERRIDE_ONLY_CAR))
	{
		const char* Key = Line;
		while (*Key == ' ' || *Key == '\t') Key++;
		const size_t Length = sizeof("car_override") - 1;
		bool CarOverride = !_strnicmp(Key, "car_override", Length) && (!Key[Length] || Key[Length] == ' ' || Key[Length] == '\t' || Key[Length] == '=');
		if (CarOverride != (Mode == CAROVERRIDE_ONLY_CAR)) return;
	}
	((void(__cdecl*)(char*))GVR_CAROVERRIDE_PARSELINE)(Line);
}

static void __cdecl CollisionSweep_LogEndOfList()
{
	static int Logged = 0;
	if (Logged++ < 20) DebugLog("CollisionSweepNaNFix: a body's end point wasn't found (a NaN position), the rest of its pairs skipped");
}

enum : DWORD { ASM_6BEE55 = ADDR(0x6BEE55), ASM_6BEEEA = ADDR(0x6BEEEA) };
// 0x6BEE50
void __declspec(naked) CollisionSweep_RigidBodyCodeCave()
{
	_asm
	{
		test esi, esi
		jz EndOfList
		mov eax, dword ptr ds : [esi + 0x10]
		cmp esi, eax
		push ASM_6BEE55 // push and retn keep the flags for the jnz there
		retn
	EndOfList:
		pushad
		call CollisionSweep_LogEndOfList
		popad
		push ASM_6BEEEA // Next body
		retn
	}
}

enum : DWORD { ASM_428515 = ADDR(0x428515), ASM_4285AA = ADDR(0x4285AA) };
// 0x428510
void __declspec(naked) CollisionSweep_AICodeCave()
{
	_asm
	{
		test esi, esi
		jz EndOfList
		mov eax, dword ptr ds : [esi + 0x10]
		cmp esi, eax
		push ASM_428515 // push and retn keep the flags for the jnz there
		retn
	EndOfList:
		pushad
		call CollisionSweep_LogEndOfList
		popad
		push ASM_4285AA // Next body
		retn
	}
}
