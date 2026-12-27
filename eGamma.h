#pragma once

#include "InGameFunctions.h"
#include "Defines.h"

// eGamma (PC and Arcade only, name from the arcade's "eGamma::SetBrightness" debug string). PC: 0xB42F2C, made by sub_74EA60.
// The brightness option goes through IDirect3DDevice9::SetGammaRamp, which only works in exclusive full screen (same on PC).
struct eGamma
{
	bool Dirty; // Ramp needs rebuilding and setting on the device
	BYTE Unknown1;
	WORD Ramp[3][256]; // D3DGAMMARAMP (red, green, blue)
};

static_assert(sizeof(eGamma) == 0x602);

#define _eGamma ADDR(0xB0B44C) // eGamma* (PC: 0xB42F2C)
#define BRIGHTNESS_SCALE 0.01f // g_Brightness (0-100) to SetBrightness (0-1), PC: flt_9C2938

inline void(__thiscall* eGamma_SetBrightness)(eGamma* Gamma, float Brightness) = (void(__thiscall*)(eGamma*, float))ADDR(0x6EF400); // PC: sub_748650
inline void(__thiscall* eGamma_Apply)(eGamma* Gamma) = (void(__thiscall*)(eGamma*))ADDR(0x6E57F0); // Rebuilds the ramp and sets it on the device if dirty (PC: sub_73BC80)

inline injector::hook_back<int(__thiscall*)(void* Cursor)> hb_eRenderFrame_MouseUpdate;
int __fastcall eRenderFrame_MouseUpdate_Hook(void* Cursor);
