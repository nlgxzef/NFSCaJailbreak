#pragma once

#include "InGameFunctions.h"

inline void(__thiscall* EAXS_StreamManager_Setup)(void* StreamManager, int Mode) = (void(__thiscall*)(void*, int))ADDR(0x4E0050); // GVR: Creates 2 streams (PC: 4, sub_51BF00)
inline void*(__thiscall* EAXS_StreamManager_GetStream)(void* StreamManager, int Index) = (void*(__thiscall*)(void*, int))ADDR(0x4CE920);
inline void(__thiscall* EAXS_Stream_Init)(void* Stream, void* StreamManager) = (void(__thiscall*)(void*, void*))ADDR(0x4CE940);
inline int(__thiscall* EAXS_Stream_Create)(void* Stream, int Voices, int Unknown, int BufferSize, int Index) = (int(__thiscall*)(void*, int, int, int, int))ADDR(0x4DCDD0); // Registers the stream in StreamManager[5 + Index]

DWORD* EAXS_StreamManager_CreateStream(DWORD* StreamManager, int Voices, int BufferSize, int Index);
inline injector::hook_back<decltype(EAXS_StreamManager_Setup)> hb_EAXS_StreamManager_Setup;
void __fastcall EAXS_StreamManager_Setup_Hook(DWORD* StreamManager, void*, int Mode);
