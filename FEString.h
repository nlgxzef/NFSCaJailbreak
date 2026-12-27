#pragma once

#include "CustomStrings.h"
#include "Defines.h"
#include "FEObject.h"
#include "FEWideString.h"

struct FEString : FEObject
{
	char* pLabelName;
	Hash LabelHash; // Language hash
	FEWideString string;
	unsigned int Format;
	int Leading;
	unsigned int MaxWidth;
};

inline injector::hook_back<decltype(GetLocalizedWideString)> hb_FEString_GetLabelString;
bool FEString_GetLabelString_Hook(wchar_t* Buffer, int BufferSize, Hash StringHash);
inline injector::hook_back<decltype(GetLocalizedWideString)> hb_FEString_GetUnlocalizedString;
bool FEString_GetUnlocalizedString_Hook(wchar_t* Buffer, int BufferSize, Hash StringHash);

// Fonts: the string render looks the font up by the string's handle and draws with the font's texture
inline void(__stdcall* FEString_Render)(FEString* String, void* Cached) = (void(__stdcall*)(FEString*, void*))ADDR(0x54A6D0); // Called at 0x558C49 (cFEngRender::RenderObject)

inline injector::hook_back<decltype(FEString_Render)> hb_FEString_Render;
void __stdcall FEString_Render_Hook(FEString* String, void* Cached);
static_assert(sizeof(FEString) == 0x78);
static_assert(offsetof(FEString, LabelHash) == 0x60);
static_assert(offsetof(FEString, string) == 0x64);
