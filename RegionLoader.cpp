#include "stdafx.h"
#include "ResourceFiles.h"
#include "Languages.h"
#include "ArcadeCareer.h"
#include "PresetCar.h"
#include "GlobalVariables.h"
#include "Settings.h"
#include "DebugLog.h"
#include "HookReferences.h"
#include "FEObject.h"
#include "InGameFunctions.h"
#include "RegionLoader.h"

// Like RegionLoader::Unload does it for InGameA and InGameB
static void UnloadExtraResourceFile(ResourceFile* File)
{
	while (!File->Loaded) ServiceResourceLoading();
	File->prev->next = File->next;
	File->next->prev = File->prev;
	ResourceFile_Destruct(File);
	bFreeToSlotPool(*(void**)_ResourceFileSlotPool, File);
	ExtraResourceFiles.erase(std::remove(ExtraResourceFiles.begin(), ExtraResourceFiles.end(), File), ExtraResourceFiles.end());
}

// 0x656847: resource files load in the order they're queued and InGameB's callback goes on with the region load, so ours go first.
// They still win: the chunk loaders below keep an extra file's data over the game's.
void __fastcall RegionLoader_InGameB_BeginLoading_Hook(ResourceFile* File, void*, void(*Callback)(void*), void* Param)
{
	if (!LoadExtraInGameResourceFile(EXTRARESOURCE_INGAME_REQUIRED))
		DebugLog("ResourceFiles: WARNING: %s is required, the PC content in it is missing", EXTRARESOURCE_INGAME_REQUIRED);
	if (OptionalResources) LoadExtraInGameResourceFile(EXTRARESOURCE_INGAME_OPTIONAL);
	hb_RegionLoader_InGameB_BeginLoading.fun(File, nullptr, Callback, Param);
}

// 0x6532DC
void __fastcall RegionLoader_InGameB_Unload_Hook(ResourceFile* File)
{
	while (!ExtraInGameResourceFiles.empty()) // Newest first
	{
		UnloadExtraResourceFile(ExtraInGameResourceFiles.back());
		ExtraInGameResourceFiles.pop_back();
	}
	hb_RegionLoader_InGameB_Unload.fun(File);
}
