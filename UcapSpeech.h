#pragma once

#include "InGameFunctions.h"

inline void(__thiscall* UcapSpeech_Init)(void* UcapSpeech, int Arg) = (void(__thiscall*)(void*, int))ADDR(0x71DC30); // ucapaudio module, vtable 0x94E050 slot 1

inline injector::hook_back<decltype(UcapSpeech_Init)> hb_UcapSpeech_Init;
void __fastcall UcapSpeech_Init_Hook(DWORD* UcapSpeech, void*, int Arg);
