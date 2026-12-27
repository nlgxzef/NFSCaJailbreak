#pragma once

#include "Defines.h"
#include "IPlayer.h"
#include "ISimable.h"

inline void(__thiscall* LocalPlayer_OnCollision)(void* Listener, BYTE* Info) = (void(__thiscall*)(void*, BYTE*))ADDR(0x705B20); // Sim::Collision::IListener, Sim::Collision::Info (PC: 0x765240)
#define _LocalPlayer_CollisionListener_vtable ADDR(0x94C230) // LocalPlayer's Sim::Collision::IListener vtable, OnCollision (PC: 0x9EC7F4)

inline injector::hook_back<decltype(LocalPlayer_OnCollision)> hb_LocalPlayer_OnCollision;
void __fastcall LocalPlayer_OnCollision_Hook(void* Listener, void*, BYTE* Info);

#define LOCALPLAYER_GETSIMABLE ADDR(0x70E420)
inline const GameAddress LocalPlayer_GetSimable_Slots[] = { 0x94C23C, 0x94C30C, 0x94C4B4 }; // IPlayer vtables of the three player classes, slot 1

ISimable* __fastcall LocalPlayer_GetSimable_Hook(IPlayer* Player, void*);
