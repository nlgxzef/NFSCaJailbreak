#pragma once

#include "WTrigger.h"

inline void(__thiscall* WCollisionAssets_RemoveTrigger)(void* CollisionAssets, WTrigger* Trigger) = (void(__thiscall*)(void*, WTrigger*))ADDR(0x78EEA0);

inline void(__thiscall* WCollisionAssets_AddTrigger)(void* CollisionAssets, WTrigger* Trigger) = (void(__thiscall*)(void*, WTrigger*))ADDR(0x78D6C0);
