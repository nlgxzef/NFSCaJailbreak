#pragma once

#include "stdafx.h"
#include "InGameFunctions.h"
#include "Defines.h"

// PC symbols (ResourceFile), arcade offsets
enum ResourceFileType
{
	RESOURCE_FILE_NONE,
	RESOURCE_FILE_GLOBAL,
	RESOURCE_FILE_FRONTEND, // BeginGameFlowUnloadingFrontEnd unloads every file of this type
	RESOURCE_FILE_INGAME,
	RESOURCE_FILE_TRACK,
	RESOURCE_FILE_NIS,
	RESOURCE_FILE_CAR,
	RESOURCE_FILE_LANGUAGE,
	RESOURCE_FILE_REPLAY
};

struct ResourceFile
{
	ResourceFile* next; // bTNode<ResourceFile>
	ResourceFile* prev;
	bool FreeMemoryOnUnload;
	int Type; // ResourceFileType
	int Flags; // 2 = allocate at the top, 4 = free after loading, 8 = compressed (decompressed when it is)
	int Unknown20;
	int MaxSize;
	char* FileName;
	char* Unknown32;
	char* ChunkFileName;
	int AllocationParams;
	int NumTransfers;
	int Loaded;
	void(*Callback)(void*);
	void* CallbackParam;
	void* Memory;
	int Size;
};
static_assert(offsetof(ResourceFile, Flags) == 16);
static_assert(offsetof(ResourceFile, FileName) == 28);
static_assert(offsetof(ResourceFile, Loaded) == 48);
static_assert(offsetof(ResourceFile, Memory) == 60);
static_assert(offsetof(ResourceFile, Size) == 64);

#define RESOURCEFILE_TYPE_GLOBAL 1 // GlobalB
#define RESOURCEFILE_TYPE_FRONTEND 2 // FrontB1, FrontB2: the front end unload unloads every file of this type
#define RESOURCEFILE_TYPE_INGAME 3 // InGameA, InGameB
#define RESOURCEFILE_FLAGS_FRONTEND 1 // FrontB2.BUN
#define RESOURCEFILE_FLAGS_GLOBAL 1 // GlobalB without the compressed flag (8): these are .BUN files
#define RESOURCEFILE_FLAGS_INGAME 0 // InGameA.bun

inline ResourceFile*(__cdecl* CreateResourceFile)(const char* FileName, int Type, int Flags, int Arg3, int MaxSize) = (ResourceFile*(__cdecl*)(const char*, int, int, int, int))ADDR(0x64ECF0); // PC: 0x6B5A60
inline void(__thiscall* ResourceFile_BeginLoading)(ResourceFile* File, void(*Callback)(void*), void* Param) = (void(__thiscall*)(ResourceFile*, void(*)(void*), void*))ADDR(0x650EB0); // PC: 0x6B5910
inline void(__thiscall* ResourceFile_Destruct)(ResourceFile* File) = (void(__thiscall*)(ResourceFile*))ADDR(0x648200); // Unloads its chunks, frees its memory
inline int(__cdecl* ServiceResourceLoading)() = (int(__cdecl*)())ADDR(0x651AB0);
inline void(__cdecl* bFreeToSlotPool)(void* SlotPool, void* Slot) = (void(__cdecl*)(void*, void*))ADDR(0x455BB0);
inline int(__cdecl* bFileSize)(const char* FileName) = (int(__cdecl*)(const char*))ADDR(0x64E440);
#define _ResourceFileSlotPool ADDR(0xA2214C) // void*

#define LOADGLOBALCHUNKS_GLOBALB_BEGINLOADING ADDR(0x652186) // LoadGlobalChunks: ResourceFile::BeginLoading for GLOBAL\GLOBALB.LZC
#define FRONTEND_FRONTB2_BEGINLOADING ADDR(0x6536F9) // GameFlowLoadingFrontEndPart1: ResourceFile::BeginLoading for FRONTEND\FRONTB2.BUN (its callback goes on with the load)
#define FRONTEND_UNLOAD ADDR(0x6570C7) // BeginGameFlowUnloadingFrontEnd: ~ResourceFile for every front end file, newest first
#define SERVICERESOURCELOADING_LOAD ADDR(0x651B78) // ServiceResourceLoading: ResourceFile::LoadResourceIfFileTransferFinished (0x64B010), loads the chunks
#define CHUNKLOADER_ANIMDIRECTORY ADDR(0x9D5F50) // bChunkLoader table: AnimDirectory (0x80037050) loader, 0x442B90
#define CHUNKUNLOADER_ANIMDIRECTORY ADDR(0x9D5FB0) // and unloader, 0x442C30
#define CHUNKLOADER_PRESETCARS ADDR(0x9D5F74) // LoaderFEPresetCars (bChunk 0x30220), 0x74E3B0
#define CHUNKUNLOADER_PRESETCARS ADDR(0x9D5FD4) // UnloaderFEPresetCars, 0x74E430: empties the whole list
#define _AnimSceneLoadData ADDR(0x9F785C) // AnimDirectory sub chunk 0x37060
#define _AnimCandidates ADDR(0x9F7844) // AnimDirectory sub chunk 0x37070
#define TEXTUREPACKLOADER_LOADHEADER ADDR(0x5183AF) // LoaderTexturePack: TexturePackHeader* InternalLoadTexturePackHeaderChunks(bChunk*) (0x5181B0)
#define TEXTUREPACKUNLOADER_UNLOADHEADER ADDR(0x518619) // UnloaderTexturePack: unloads the header chunks and deletes the TexturePack (0x518520)
#define TEXTUREPACKHEADER_PACK 112 // TexturePack*
#define TEXTUREPACKHEADER_INDEX 116 // TextureIndexEntry[] (hash, TextureInfo*), count in TexturePack +0x18
#define TEXTUREPACK_NUMTEXTURES 0x18
inline void*(__thiscall* TexturePack_GetTextureInfo)(void* Pack, unsigned int TextureHash) = (void*(__thiscall*)(void*, unsigned int))ADDR(0x514BC0); // Only a loaded texture

// eTexture_CreatePlatInfo (0x6D4F40): the D3D side of a texture
struct TextureInfoPlatInfo
{
	void* Next;
	void* Prev;
	unsigned int RenderState; // RenderState::Init
	unsigned int Format; // D3DFORMAT
	void* pD3DTexture; // IDirect3DTexture9*, released and recreated by eTexture_CreatePlatInfo
};

// The start of TextureInfo (PS3 and arcade IDBs), the rest isn't used here
struct TextureInfo
{
	TextureInfoPlatInfo* PlatInfo; // TextureInfoPlatInterface
	void* Next;
	void* Prev;
	unsigned int NameHash;
	unsigned int ClassNameHash;
	int ImagePlacement;
	int PalettePlacement;
	int ImageSize;
	int PaletteSize;
	int BaseImageSize;
	short Width;
	short Height;
};

#define EXTRARESOURCE_GLOBAL_REQUIRED "GLOBAL\\GLOBAL_ARCADEJAILBREAK_REQUIRED.BUN"
#define EXTRARESOURCE_GLOBAL_OPTIONAL "GLOBAL\\GLOBAL_ARCADEJAILBREAK_OPTIONAL.BUN"
#define EXTRARESOURCE_FRONTEND_REQUIRED "FRONTEND\\FRONTEND_ARCADEJAILBREAK_REQUIRED.BUN"
#define EXTRARESOURCE_FRONTEND_OPTIONAL "FRONTEND\\FRONTEND_ARCADEJAILBREAK_OPTIONAL.BUN"
#define EXTRARESOURCE_INGAME_REQUIRED "GLOBAL\\INGAME_ARCADEJAILBREAK_REQUIRED.BUN"
#define EXTRARESOURCE_INGAME_OPTIONAL "GLOBAL\\INGAME_ARCADEJAILBREAK_OPTIONAL.BUN"

// Extra resource files win over the game's, like GlobalA over GlobalB: their AnimDirectory is used over InGameB's, and their
// PresetCars replace the ones with the same name, and their textures are found before any other texture with the same hash.
// FNG packages in them load like the game's (<name>_PC.fng take the place of <name>.fng, see PCFNGs).
// Global files load after GlobalB and stay. Front end and in-game files load before FrontB2 / InGameB (so they're loaded when its
// callback goes on with the load) and unload with them.
inline injector::hook_back<void(__fastcall*)(ResourceFile* File, void*, void(*Callback)(void*), void* Param)> hb_LoadGlobalChunks_BeginLoading;
void __fastcall LoadGlobalChunks_BeginLoading_Hook(ResourceFile* File, void*, void(*Callback)(void*), void* Param);
bool LoadExtraGlobalResourceFile(const char* FileName);
bool LoadExtraInGameResourceFile(const char* FileName); // Unloaded with InGameB
bool LoadExtraFrontEndResourceFile(const char* FileName); // Unloaded with the front end
inline injector::hook_back<void(__fastcall*)(ResourceFile* File, void*, void(*Callback)(void*), void* Param)> hb_FrontEnd_FrontB2_BeginLoading;
void __fastcall FrontEnd_FrontB2_BeginLoading_Hook(ResourceFile* File, void*, void(*Callback)(void*), void* Param);
inline injector::hook_back<void(__fastcall*)(ResourceFile* File)> hb_FrontEnd_Unload;
void __fastcall FrontEnd_Unload_Hook(ResourceFile* File);

inline injector::hook_back<void(__fastcall*)(ResourceFile* File)> hb_ResourceFile_LoadResource;
void __fastcall ResourceFile_LoadResource_Hook(ResourceFile* File);

inline int(__cdecl* hb_LoaderAnimDirectory)(BYTE* Chunk) = nullptr;
inline int(__cdecl* hb_UnloaderAnimDirectory)(BYTE* Chunk) = nullptr;
int __cdecl LoaderAnimDirectory_Hook(BYTE* Chunk);
int __cdecl UnloaderAnimDirectory_Hook(BYTE* Chunk);
inline int(__cdecl* hb_LoaderFEPresetCars)(BYTE* Chunk) = nullptr;
inline int(__cdecl* hb_UnloaderFEPresetCars)(BYTE* Chunk) = nullptr;
int __cdecl LoaderFEPresetCars_Hook(BYTE* Chunk);
int __cdecl UnloaderFEPresetCars_Hook(BYTE* Chunk);

// --- <Language>_JAILBREAK.BIN: loads and unloads with <Language>_GLOBAL.BIN. Its language chunk named Jailbreak gets a string table of its own
// (the game has three: Global, Online and one for FrontEnd / InGame), searched before the game's by every string lookup.
#define LANGUAGECHUNK_NAME_JAILBREAK "Jailbreak"
#define LANGUAGEFILE_SUFFIX_JAILBREAK "_JAILBREAK.BIN" // In place of _GLOBAL.BIN
#define BCHUNK_LANGUAGE 0x39000
#define CHUNKLOADER_LANGUAGE ADDR(0x9D5F5C) // bChunkLoader table: language chunk loader, 0x526830
#define CHUNKUNLOADER_LANGUAGE ADDR(0x9D5FBC) // and unloader, 0x5268D0
#define _LanguageInfos ADDR(0x9D1050) // LanguageInfo[], up to _CurrentLanguage. Languages_Install replaces it, use GetLanguageInfo
#define _CurrentLanguage ADDR(0x9D11BC) // int
enum : DWORD { _LoadLanguageFile = ADDR(0x526200) }; // ResourceFile* (edi = FileName, char Wait): in the language memory pool if it fits
#define _SearchStringTableFunction ADDR(0x526550) // const char* (edx = Hash, ecx = Count, ebx = Table), keeps edx

struct LanguageNumberFormat // For bPrintf's %$
{
	char Decimal;
	char Thousands;
	char Grouping; // Digits between two Thousands, 0 = none
	char Unknown3;
};

struct LanguageInfo
{
	int Language;
	const char* Name;
	const char* GlobalFile; // LANGUAGES\<Language>_GLOBAL.BIN
	const char* FrontEndFile;
	const char* InGameFile;
	void* Textures;
	LanguageNumberFormat* NumberFormat;
};
static_assert(sizeof(LanguageInfo) == 28);

struct LanguageChunk // bChunk 0x39000
{
	DWORD ID;
	DWORD Size;
	int NumStrings;
	int TableOffset; // From NumStrings: StringTableEntry[], sorted by hash
	int StringsOffset; // From NumStrings: the strings; each entry's String is an offset into them until loaded
	char Name[1]; // Global, Online, FrontEnd, InGame
};
static_assert(offsetof(LanguageChunk, Name) == 0x14);

struct StringTableEntry
{
	Hash StringHash;
	const char* String;
};

inline int(__cdecl* UnloadLanguageFile)(ResourceFile* File) = (int(__cdecl*)(ResourceFile*))ADDR(0x6531A0); // Waits for it to load, unloads, frees
inline int(__cdecl* bFileExists)(const char* FileName) = (int(__cdecl*)(const char*))ADDR(0x64E4A0);

inline injector::hook_back<void*(__cdecl*)(char Global, char FrontEnd, char InGame, char Wait)> hb_LoadLanguageResources;
void* __cdecl LoadLanguageResources_Hook(char Global, char FrontEnd, char InGame, char Wait);
inline int(__cdecl* hb_LoaderLanguage)(BYTE* Chunk) = nullptr;
inline int(__cdecl* hb_UnloaderLanguage)(BYTE* Chunk) = nullptr;
int __cdecl LoaderLanguage_Hook(BYTE* Chunk);
int __cdecl UnloaderLanguage_Hook(BYTE* Chunk);
inline injector::hook_back<void(*)()> hb_SearchStringTable;
void SearchStringTable_Hook();
const char* SearchJailbreakLanguageFile(Hash StringHash); // nullptr if it isn't loaded or doesn't have it
void JailbreakLanguageFile_Install();
void StringTable_Install(); // For the Jailbreak strings and FallbackToEnglishSubs

// --- Language select at boot (LS_LangSelect.fng, in FrontB2). FEBootFlowStateManager adds it when BuildRegion::ShowLanguageSelect is true,
// and the screen lists the languages BuildRegion::IsLanguageAvailable allows (English and Mexican). Picking one calls SetLanguage.
#define BOOTFLOW_SHOWLANGUAGESELECT ADDR(0x5333A5) // FEBootFlowStateManager::InitStateList: BuildRegion::ShowLanguageSelect (0x5A42A0, returns false)
struct MenuScreen;
#define BOOTFLOW_LANGUAGESELECT_TIMEOUT (ADDR(0x527A3D) + 2) // FEBootFlowStateManager::GetScreenTimeoutValue: fld 10.0, the seconds until the boot flow (0x5446A0) goes on without a choice
inline LanguageInfo*(__cdecl* GetLanguageInfo)(int Language) = (LanguageInfo*(__cdecl*)(int))ADDR(0x526080); // nullptr if the table doesn't have it
inline const char*(__cdecl* GetLanguageName)(int Language) = (const char*(__cdecl*)(int))ADDR(0x5260C0);
void LanguageSelect_Install();

inline injector::hook_back<BYTE*(__cdecl*)(BYTE* Chunk)> hb_TexturePack_LoadHeader;
BYTE* __cdecl TexturePack_LoadHeader_Hook(BYTE* Chunk);
inline injector::hook_back<void(__cdecl*)(BYTE* Chunk)> hb_TexturePack_UnloadHeader;
void __cdecl TexturePack_UnloadHeader_Hook(BYTE* Chunk);
inline injector::hook_back<void*(__cdecl*)(unsigned int TextureHash, int ReturnDefault, int IncludeUnloaded)> hb_GetTextureInfo;
void* __cdecl GetTextureInfo_Hook(unsigned int TextureHash, int ReturnDefault, int IncludeUnloaded);

void GetTextureInfo_Install(); // For the extra resources and the language textures
void ExtraResources_Install();

extern std::vector<ResourceFile*> ExtraInGameResourceFiles;

extern std::vector<ResourceFile*> ExtraResourceFiles;
