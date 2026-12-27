#pragma once

#include "Defines.h"
#include "FEObject.h"

// PS3 symbols, PC and Arcade offsets (PS3: HudElement 0x20 bytes, FEngHud bases 0x28 bytes)
struct HudElement
{
	void* vtable;
	BYTE Unknown4[4];
	void* Objects[2]; // List of the objects shown and hidden with the element
	const char* pPackageName;
	BYTE Unknown14[0x14]; // Mask, CurrentHudFeatures
};

static_assert(offsetof(HudElement, Objects) == 0x8);
static_assert(offsetof(HudElement, pPackageName) == 0x10);
static_assert(sizeof(HudElement) == 0x28);

inline void(__thiscall* HudElement_Toggle)(HudElement* Element, unsigned __int64 Features) = (void(__thiscall*)(HudElement*, unsigned __int64))ADDR(0x57C7A0);

inline void(__thiscall* HudElement_AddObject)(void* Objects, FEObject* Object) = (void(__thiscall*)(void*, FEObject*))ADDR(0x584DA0); // Shown and hidden with the element

inline void(__thiscall* HudElement_RegisterObject)(void* ObjectList, FEObject* Object) = (void(__thiscall*)(void*, FEObject*))ADDR(0x584DA0); // HudElement::Objects

#define HUDELEMENT_PACKAGENAME 0x10 // const char*, as GVR's Tachometer::Update reads it
