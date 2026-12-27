#pragma once

#include "Defines.h"
#include "UTLCOMIUnknown.h"

struct INIS : UTLCOMIUnknown
{
	bool IsWorldMomement() { return VCall<bool>(this, 18); } // The player can drive during the scene (PS3 symbol, with its typo)
};

inline injector::hook_back<void*(__thiscall*)(void*, void*)> hb_INIS_Construct;
void* __fastcall INIS_Construct_Log(void* NIS, void*, void* Param);

#define _INIS_mInstance ADDR(0xB15E94)           // INIS* UTL::Collections::Singleton<INIS>::mInstance
