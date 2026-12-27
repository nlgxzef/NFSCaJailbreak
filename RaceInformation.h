#pragma once

#include "FEObject.h"

// GVR rewrote RaceInformation::Update (0x5885F0, ctor 0x58BF20): it prints LAP into the header (0x44EB106B) and hides it, and never fills PS3's
// lap number / total / percent objects, so the PC HUD's leaderboard header read UNLOCALIZED. RaceInformation_Update_Hook runs PS3's header part after it.
#define RACEINFORMATION_VTABLE_UPDATE ADDR(0x8C3B68) // RaceInformation vtable 0x8C3B64, slot 1: Update(IPlayer*)

// Normal races only: GVR paints the race time white after printing it ([HUD] PCHUDTimeColor keeps the PC HUD's own color, as PC does)
#define RACEINFORMATION_UPDATE_SETTIMECOLOR ADDR(0x588DB0) // FEObject::SetColor(FEColor const&, bool)
inline injector::hook_back<void(__thiscall*)(FEObject* Object, const int* Color, bool Relative)> hb_RaceInformation_SetTimeColor;
void __fastcall RaceInformation_SetTimeColor_Hook(FEObject* Object, void*, const int* Color, bool Relative);

inline void(__thiscall* RaceInformation_Update)(void* RaceInformation, void* Player) = (void(__thiscall*)(void*, void*))ADDR(0x5885F0);
inline injector::hook_back<decltype(RaceInformation_Update)> hb_RaceInformation_Update;
void __fastcall RaceInformation_Update_Hook(void* RaceInformation, void*, void* Player);
