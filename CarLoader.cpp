#include "stdafx.h"
#include "CarLoader.h"
#include "DebugLog.h"

// eStreamingPackLoader's pack list (+0x18), searched without reordering it as FindLoadedStreamingPack does
static eStreamingPack* FindStreamingPack(const char* Filename)
{
	eStreamingPackList* List = (eStreamingPackList*)(_TheStreamingPackLoader + 0x18);
	for (eStreamingPack* Pack = List->Head; Pack && Pack != (eStreamingPack*)List; Pack = Pack->Next)
		if (Pack->Filename && !_stricmp(Pack->Filename, Filename)) return Pack;
	return nullptr;
}

void __fastcall CarLoader_LoadSolidPack_Hook(void* CarLoader, void*, LoadedSolidPack* Pack, int Async)
{
	eStreamingPack* StreamingPack = (Async && Pack && Pack->Filename) ? FindStreamingPack(Pack->Filename) : nullptr;
	bool HeaderLoaded = StreamingPack && StreamingPack->HeaderLoaded && !StreamingPack->LoadingInfo; // No load running: nobody will call back

	CarLoader_LoadSolidPack(CarLoader, Pack, Async);

	if (HeaderLoaded && Pack->LoadState == LOADEDSOLIDPACK_LOADING)
	{
		DebugLog("CarLoader: %s was already loaded (%d references), finishing its load", Pack->Filename, StreamingPack->RefCount); // TEMPORARY
		CarLoader_LoadedSolidPackCallbackBridge(Pack);
	}
}

// CARLOADER_UNLOAD_CALL_UNLOADRIDEINFO ([Fixes] CarUnloadCrashFix): don't free a car that's still loading, like PC.
// Loaded cars are still freed at once as GVR does, only the loading ones are left to CarLoader's cleanup.
void __fastcall CarLoader_Unload_UnloadRideInfo_Hook(void* CarLoader, void*, LoadedRideInfo* Ride, int UnloadAll)
{
	if (Ride->LoadState == CARLOADSTATE_LOADING)
	{
		DebugLog("CarUnloadCrashFix: %s is still loading, not unloaded", Ride->Name);
		return;
	}
	CarLoader_UnloadRideInfo(CarLoader, Ride, UnloadAll);
}
