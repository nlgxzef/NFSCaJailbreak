#pragma once

#include "InGameFunctions.h"
#include "Defines.h"
#include "FEPackage.h"
#include "FEngHud.h"

void DebugLog(const char* Format, ...);
float* DebugLog_GetPlayerPosition();
extern DWORD DebugLog_RaceStartTime;
void DebugLog_TrackStreamer(const char* When);
inline injector::hook_back<void(__cdecl*)(const char* Format, ...)> hb_GamePrintf_459B60;
inline injector::hook_back<void(__cdecl*)(const char* Format, ...)> hb_GamePrintf_7954E0;
void __cdecl GamePrintf_Log(const char* Format, ...);
void DebugLog_RaceStart();
void DebugLog_Packages();
void __cdecl DebugLog_PackageMessage(Hash Message, struct FEPackage* Package, void* Caller);
void DebugLog_Hud(struct FEngHud* Hud, unsigned int Features);

// TEMPORARY ([Debug] AudioTrace): the game's CreateFileA and fopen imports log each audio file's first open and every file that fails to open
#define IAT_CREATEFILEA ADDR(0x8A8164)
#define IAT_FOPEN ADDR(0x8A824C)
#define IAT__OPEN ADDR(0x8A8398) // MSVCR71 _open (callers 0x7AD67C, 0x7AD955): opens files inside the CRT, past the CreateFileA import
void AudioTrace_Install();
#define _AudioMemoryPool ADDR(0x9CBB48) // int, pool number (InitializeSoundDriver 0x4E2EF0: 32 MB with sound on, like PC)
// bCountFreeMemory (0x459580) is in ScreenPrintf.h
inline int(__cdecl* bLargestMalloc)(int Pool) = (int(__cdecl*)(int))ADDR(0x4595E0);
void DebugLog_AudioPool(const char* When);
// TEMPORARY ([Debug] AudioTrace): every named audio allocation (AudioMalloc) until bFree releases it, listed by name with the audio pool lines
#define AUDIOMALLOC ADDR(0x4CABF0) // stdcall (int Size, const char* Name, bool Flag): the audio pool, or the main heap when the pool is full
#define BFREE ADDR(0x45ADA0) // cdecl (void* Pointer)
void DebugLog_Vehicles(const char* When);

// TEMPORARY ([Debug] AudioTrace): sound loading and unloading, AEMS banks and CSIS interfaces
#define _AemsDebugPrints ADDR(0x9FF47C) // int, never set by the game: EAXAemsManager's own debug prints (0x459B60)
#define SNDAEMS_ADDMODULEBANK_CALL ADDR(0x4D30F0) // sub_4D30D0 (0x7B1254)
#define CSIS_FINDHANDLE ADDR(0x7E460B) // cdecl: looks a class, function or global up by name in the registered interfaces, -5 = not there
#define _CsisInterfaces ADDR(0xB568FC) // Registered .csi interfaces: list nodes at +32 of each file
#define _EAXAemsManager_Banks ADDR(0x9FFC30) // AemsBank[76]
#define _EAXAemsManager_NumBanks ADDR(0x9FF700) // int
#define _SoundFlags ADDR(0xA271E0)

struct AemsBank // 88 bytes, as InitiateLoad (0x4DBE20) uses them
{
	int Type;
	int Unknown4;
	const char* FileName;
	int Directory;
	int Flag;
	int Location; // 1 main heap, 2 track streamer, 3 audio pool or slot
	void* Slot;
	void* Memory;
	void* Unknown20;
	int Size;
	int Module; // SNDAEMS_addmodulebank's result, negative = failed
	bool Loaded;
	bool Resolved;
	BYTE Unknown2E[42];
};
static_assert(sizeof(AemsBank) == 88);

void DebugLog_AudioState(const char* When);
