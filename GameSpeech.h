#pragma once

#include "InGameFunctions.h"

inline int(__thiscall* GameSpeech_Init)(void* GameSpeech, int Arg) = (int(__thiscall*)(void*, int))ADDR(0x71D4A0); // copspeech module, vtable 0x94E5A0 slot 1

inline injector::hook_back<decltype(GameSpeech_Init)> hb_GameSpeech_Init;
int __fastcall GameSpeech_Init_Hook(DWORD* GameSpeech, void*, int Arg);

// Speech::Cache shutdown (arcade 0x71E030, PC 0x782050, from EAXSound's DestroySoundDriver 0x4E6BD0) frees the cache's memory block (bFree, call 0x71E05B)
// and then closes the "Speech Cache Memory Pool" over it (bCloseMemoryPool, call 0x71E067). A pool that still holds samples prints its allocations on close,
// sorting a list whose nodes are in the freed block: access violation at 0x458069 (bList::Sort), caught by CloseEverything, which then skips the rest of shutdown.
// The same function then frees each cached sample (call 0x71E0BD), which are allocations of that pool, so it has to stay open until the end.
// The arcade only keeps speech samples with RestoreSpeech (GVR turned speech off). [Fixes] SpeechCacheShutdownFix: both calls only record their argument,
// and the calls of the shutdown (0x4D2BB2 from the speech manager's destructor, 0x71E15D) close the pool and free its block after it returns.
#define SPEECHCACHE_SHUTDOWN_FREE_CALL ADDR(0x71E05B)
#define SPEECHCACHE_SHUTDOWN_CLOSEPOOL_CALL ADDR(0x71E067)
inline const GameAddress SpeechCache_Shutdown_Calls[] = { 0x4D2BB2, 0x71E15D };
#define BCLOSEMEMORYPOOL ADDR(0x45AA90) // cdecl (int PoolIndex)
inline void(__thiscall* SpeechCache_Shutdown)(void* Cache) = (void(__thiscall*)(void*))ADDR(0x71E030);

void __cdecl SpeechCache_Shutdown_DeferFree(void* Block);
void __cdecl SpeechCache_Shutdown_DeferClosePool(int PoolIndex);
void __fastcall SpeechCache_Shutdown_Hook(void* Cache);
