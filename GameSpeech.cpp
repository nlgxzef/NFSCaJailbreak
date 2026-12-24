#include "stdafx.h"
#include "GameSpeech.h"
#include "EAXS_StreamManager.h"
#include "DebugLog.h" // BFREE

// PC (sub_781560): Stream for copspeech, GVR removed it
int __fastcall GameSpeech_Init_Hook(DWORD* GameSpeech, void*, int Arg)
{
	GameSpeech[11] = (DWORD)EAXS_StreamManager_GetStream(*(void**)_EAXS_StreamManager, 2);
	return hb_GameSpeech_Init.fun(GameSpeech, Arg);
}

// The two calls keep their arguments and stack cleanup (add esp, 8 after the second): they only record them.
static void* SpeechCacheBlock;
static int SpeechCachePool = -1;

void __cdecl SpeechCache_Shutdown_DeferFree(void* Block)
{
	SpeechCacheBlock = Block;
}

void __cdecl SpeechCache_Shutdown_DeferClosePool(int PoolIndex)
{
	SpeechCachePool = PoolIndex;
}

void __fastcall SpeechCache_Shutdown_Hook(void* Cache)
{
	SpeechCache_Shutdown(Cache); // Frees the cached samples while their pool is still open
	if (SpeechCachePool >= 0) ((void(__cdecl*)(int))BCLOSEMEMORYPOOL)(SpeechCachePool);
	if (SpeechCacheBlock) ((void(__cdecl*)(void*))BFREE)(SpeechCacheBlock);
	SpeechCachePool = -1;
	SpeechCacheBlock = nullptr;
}
