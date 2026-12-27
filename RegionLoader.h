#pragma once

#include "ResourceFiles.h"

#define REGIONLOADER_INGAMEB_BEGINLOADING ADDR(0x656847) // RegionLoader::LoadHandler: ResourceFile::BeginLoading for GLOBAL\INGAMEB.LZC (its callback goes on with the load)

#define REGIONLOADER_INGAMEB_UNLOAD ADDR(0x6532DC) // RegionLoader::Unload: ~ResourceFile for InGameB

inline injector::hook_back<void(__fastcall*)(ResourceFile* File, void*, void(*Callback)(void*), void* Param)> hb_RegionLoader_InGameB_BeginLoading;
void __fastcall RegionLoader_InGameB_BeginLoading_Hook(ResourceFile* File, void*, void(*Callback)(void*), void* Param);
inline injector::hook_back<void(__fastcall*)(ResourceFile* File)> hb_RegionLoader_InGameB_Unload;
void __fastcall RegionLoader_InGameB_Unload_Hook(ResourceFile* File);
