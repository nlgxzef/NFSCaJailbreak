#pragma once

#include "InGameFunctions.h"
#include "Defines.h"
#include "LoadedSolidPack.h"

// CarLoader::LoadSolidPack (arcade 0x76E4A0, called from CarLoader::ServiceLoading at 0x76F8A4) asks eStreamingPackLoader::LoadStreamingPack (0x516060)
// for a car's GEOMETRY.BIN and waits for LoadedSolidPackCallbackBridge (0x740990). When the pack is already in the streaming pack list,
// LoadStreamingPack only adds a reference and never calls back: TheCarLoader stays LoadingInProgress and the race load waits forever
// (seen after the wingman screen kept BRERA's pack with 2 references). With the header already loaded, the hook calls back itself.
#define CARLOADER_LOADSOLIDPACK_CALL ADDR(0x76F8A4)
#define _TheStreamingPackLoader ADDR(0xA03774)
#define _TheCarLoader ADDR(0xB3FDE8)

struct eStreamingPackHeaderLoadingInfo
{
	int HeaderChunksSize;
	int HeaderChunksMemCopied;
	void(__cdecl* LoadingDoneCallback)(void*);
	void* LoadingDoneCallbackParam;
};

struct TexturePackHeader // PS3 layout
{
	int Version;
	char Name[28];
	char Filename[64];
	Hash FilenameHash;
	unsigned int PermChunkByteOffset;
	unsigned int PermChunkByteSize;
	int EndianSwapped;
	void* pTexturePack; // TexturePack
	void* TextureIndexEntryTable;
	void* TextureStreamEntryTable;
};
static_assert(sizeof(TexturePackHeader) == 124);

struct eStreamingEntry // PS3 layout
{
	unsigned int NameHash;
	unsigned int ChunkByteOffset;
	int ChunkByteSize;
	int UncompressedSize;
	BYTE UserFlags;
	BYTE Flags;
	unsigned short RefCount;
	BYTE* ChunkData;
};
static_assert(sizeof(eStreamingEntry) == 24);

struct eStreamingPack // PS3 layout
{
	eStreamingPack* Next;
	eStreamingPack* Prev;
	const char* Filename;
	short HeaderMemoryPoolNum;
	char DisabledFlag;
	eStreamingPackHeaderLoadingInfo* LoadingInfo;
	int HeaderLoaded;
	int HeaderSize;
	void* HeaderChunks;
	void* pResourceFile;
	eStreamingEntry* StreamingEntryTable;
	int StreamingEntryNumEntries;
	int NumLoadsPending;
	int NumLoadedStreamingEntries;
	int NumLoadedBytes;
	int RefCount;
	void* SolidListHeader;
	TexturePackHeader* pTexturePackHeader;
};
static_assert(sizeof(eStreamingPack) == 68);

#define _eStreamingTexturePackLoader ADDR(0xA07934) // eStreamPackLoader
inline eStreamingPack*(__thiscall* eStreamPackLoader_GetLoadedStreamingPack)(void* Loader, const char* FileName) = (eStreamingPack*(__thiscall*)(void*, const char*))ADDR(0x513D10); // Also moves it to the front of the list

struct eStreamingPackList { eStreamingPack* Head; eStreamingPack* Tail; };

inline void(__thiscall* CarLoader_LoadSolidPack)(void* CarLoader, LoadedSolidPack* Pack, int Async) = (void(__thiscall*)(void*, LoadedSolidPack*, int))ADDR(0x76E4A0);
inline void(__cdecl* CarLoader_LoadedSolidPackCallbackBridge)(LoadedSolidPack* Pack) = (void(__cdecl*)(LoadedSolidPack*))ADDR(0x740990);

void __fastcall CarLoader_LoadSolidPack_Hook(void* CarLoader, void*, LoadedSolidPack* Pack, int Async);

// CarLoader::Unload (arcade 0x76C850): PC (0x7E1B00) and PS3 only unload a car with no instances left right away while it's still queued,
// a loading or loaded one waits for CarLoader's own cleanup (UnloadEverything waits for the pending reads first).
// GVR's unloads it in any state: leaving the front end right after the garage started loading a car (setting a crew member active)
// freed its GEOMETRY.BIN with reads pending ("****SAFETY!"), and their callback wrote into it (crash at 0x511E1D).
#define CARLOADER_UNLOAD_CALL_UNLOADRIDEINFO ADDR(0x76C8D1)

enum CarLoadState { CARLOADSTATE_QUEUED, CARLOADSTATE_LOADING, CARLOADSTATE_LOADED, CARLOADSTATE_UNLOADED };

struct LoadedRideInfo // PS3 symbols, PC and arcade layout
{
	LoadedRideInfo* Next;
	LoadedRideInfo* Prev;
	int NumInstances;
	CarLoadState LoadState;
	int HighPriority;
	int PrintedLoading;
	int IsPlayerCar;
	BYTE TheRideInfo[0xBF0]; // RideInfo
	void* pCarTypeInfo;
	char Name[24];
};

static_assert(offsetof(LoadedRideInfo, LoadState) == 0xC);
static_assert(offsetof(LoadedRideInfo, Name) == 0xC10);

inline void(__thiscall* CarLoader_UnloadRideInfo)(void* CarLoader, LoadedRideInfo* Ride, int UnloadAll) = (void(__thiscall*)(void*, LoadedRideInfo*, int))ADDR(0x766260); // PC: 0x7DB680
void __fastcall CarLoader_Unload_UnloadRideInfo_Hook(void* CarLoader, void*, LoadedRideInfo* Ride, int UnloadAll);
