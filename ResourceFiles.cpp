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
#include "BuildRegion.h"
#include "LanguageSelectScreen.h"
#include "MemcardManager.h"
#include "RegionLoader.h"
#include <unordered_set>
#include <vector>
#include <algorithm>
#include <string>

std::vector<ResourceFile*> ExtraResourceFiles; // Global and in-game
std::vector<ResourceFile*> ExtraInGameResourceFiles;
static ResourceFile* LoadingResourceFile = nullptr; // File whose chunks are being loaded (ServiceResourceLoading)

static bool IsExtraResourceFile(ResourceFile* File) { return File && std::find(ExtraResourceFiles.begin(), ExtraResourceFiles.end(), File) != ExtraResourceFiles.end(); }
static bool IsLoadingExtraResource() { return IsExtraResourceFile(LoadingResourceFile); }

static ResourceFile* LoadExtraResourceFile(const char* FileName, int Type, int Flags)
{
	if (bFileSize(FileName) <= 0)
	{
		DebugLog("ResourceFiles: %s not found", FileName);
		return nullptr;
	}
	ResourceFile* File = CreateResourceFile(FileName, Type, Flags, 0, 0);
	if (!File) return nullptr;
	ExtraResourceFiles.push_back(File);
	ResourceFile_BeginLoading(File, nullptr, nullptr);
	DebugLog("ResourceFiles: loading %s", FileName);
	return File;
}

bool LoadExtraGlobalResourceFile(const char* FileName)
{
	return LoadExtraResourceFile(FileName, RESOURCEFILE_TYPE_GLOBAL, RESOURCEFILE_FLAGS_GLOBAL) != nullptr;
}

bool LoadExtraFrontEndResourceFile(const char* FileName)
{
	return LoadExtraResourceFile(FileName, RESOURCEFILE_TYPE_FRONTEND, RESOURCEFILE_FLAGS_FRONTEND) != nullptr; // The front end unload takes it
}

bool LoadExtraInGameResourceFile(const char* FileName)
{
	ResourceFile* File = LoadExtraResourceFile(FileName, RESOURCEFILE_TYPE_INGAME, RESOURCEFILE_FLAGS_INGAME);
	if (File) ExtraInGameResourceFiles.push_back(File);
	return File != nullptr;
}


// 0x652186
void __fastcall LoadGlobalChunks_BeginLoading_Hook(ResourceFile* File, void*, void(*Callback)(void*), void* Param)
{
	hb_LoadGlobalChunks_BeginLoading.fun(File, nullptr, Callback, Param); // GlobalB first, then ours win
	if (!LoadExtraGlobalResourceFile(EXTRARESOURCE_GLOBAL_REQUIRED))
		DebugLog("ResourceFiles: WARNING: %s is required, the PC content in it is missing", EXTRARESOURCE_GLOBAL_REQUIRED);
	if (OptionalResources) LoadExtraGlobalResourceFile(EXTRARESOURCE_GLOBAL_OPTIONAL);
}

// 0x6536F9: like InGameB below, ours go first
void __fastcall FrontEnd_FrontB2_BeginLoading_Hook(ResourceFile* File, void*, void(*Callback)(void*), void* Param)
{
	if (!LoadExtraFrontEndResourceFile(EXTRARESOURCE_FRONTEND_REQUIRED))
		DebugLog("ResourceFiles: WARNING: %s is required, the PC content in it is missing", EXTRARESOURCE_FRONTEND_REQUIRED);
	if (OptionalResources) LoadExtraFrontEndResourceFile(EXTRARESOURCE_FRONTEND_OPTIONAL);
	hb_FrontEnd_FrontB2_BeginLoading.fun(File, nullptr, Callback, Param);
}

// 0x6570C7: the front end unload unloads every front end file, ours too
void __fastcall FrontEnd_Unload_Hook(ResourceFile* File)
{
	ExtraResourceFiles.erase(std::remove(ExtraResourceFiles.begin(), ExtraResourceFiles.end(), File), ExtraResourceFiles.end());
	hb_FrontEnd_Unload.fun(File);
}

// 0x651B78
void __fastcall ResourceFile_LoadResource_Hook(ResourceFile* File)
{
	ResourceFile* Previous = LoadingResourceFile;
	LoadingResourceFile = File;
	hb_ResourceFile_LoadResource.fun(File);
	LoadingResourceFile = Previous;
}

// --- AnimDirectory: the game has one scene load data and one anim candidates pointer, loading replaces them, unloading clears them ---
struct ExtraAnimDirectory
{
	BYTE* Chunk;
	void* SceneLoadData;
	void* AnimCandidates;
};
static std::vector<ExtraAnimDirectory> ExtraAnimDirectories; // The newest wins
static void* GameSceneLoadData = nullptr; // The game's own (InGameB), used again when no extra one is loaded
static void* GameAnimCandidates = nullptr;

static void ApplyAnimDirectory()
{
	void* SceneLoadData = GameSceneLoadData;
	void* AnimCandidates = GameAnimCandidates;
	for (const ExtraAnimDirectory& Extra : ExtraAnimDirectories)
	{
		if (Extra.SceneLoadData) SceneLoadData = Extra.SceneLoadData;
		if (Extra.AnimCandidates) AnimCandidates = Extra.AnimCandidates;
	}
	*(void**)_AnimSceneLoadData = SceneLoadData;
	*(void**)_AnimCandidates = AnimCandidates;
}

int __cdecl LoaderAnimDirectory_Hook(BYTE* Chunk)
{
	*(void**)_AnimSceneLoadData = nullptr;
	*(void**)_AnimCandidates = nullptr;
	int Result = hb_LoaderAnimDirectory(Chunk);
	if (Result)
	{
		if (IsLoadingExtraResource())
		{
			ExtraAnimDirectories.push_back({ Chunk, *(void**)_AnimSceneLoadData, *(void**)_AnimCandidates });
			DebugLog("ResourceFiles: AnimDirectory from %s", LoadingResourceFile->FileName);
		}
		else
		{
			if (*(void**)_AnimSceneLoadData) GameSceneLoadData = *(void**)_AnimSceneLoadData;
			if (*(void**)_AnimCandidates) GameAnimCandidates = *(void**)_AnimCandidates;
		}
	}
	ApplyAnimDirectory();
	return Result;
}

int __cdecl UnloaderAnimDirectory_Hook(BYTE* Chunk)
{
	int Result = hb_UnloaderAnimDirectory(Chunk);
	if (Result)
	{
		auto Extra = std::find_if(ExtraAnimDirectories.begin(), ExtraAnimDirectories.end(), [Chunk](const ExtraAnimDirectory& Entry) { return Entry.Chunk == Chunk; });
		if (Extra != ExtraAnimDirectories.end()) ExtraAnimDirectories.erase(Extra);
		else
		{
			GameSceneLoadData = nullptr;
			GameAnimCandidates = nullptr;
		}
	}
	ApplyAnimDirectory();
	return Result;
}

// --- PresetCars: the game finds a preset by name, the first one in the list ---
// An extra file's presets go to the front of the list and the ones with the same name leave it; they come back when it unloads.
struct ExtraPresetCars
{
	BYTE* Chunk;
	std::vector<PresetCar*> Replaced;
};
static std::vector<ExtraPresetCars> ExtraPresetChunks;

static void PresetCar_Unlink(PresetCar* Preset)
{
	((PresetCar*)Preset->prev)->next = Preset->next;
	((PresetCar*)Preset->next)->prev = Preset->prev;
}

static void PresetCar_AddHead(PresetCar* Preset)
{
	PresetCarList* List = (PresetCarList*)_PresetCarList;
	Preset->next = List->head;
	Preset->prev = List;
	List->head->prev = Preset;
	List->head = Preset;
}

static void PresetCar_AddTail(PresetCar* Preset)
{
	PresetCarList* List = (PresetCarList*)_PresetCarList;
	Preset->next = List;
	Preset->prev = List->tail;
	List->tail->next = Preset;
	List->tail = Preset;
}

int __cdecl LoaderFEPresetCars_Hook(BYTE* Chunk)
{
	int Result = hb_LoaderFEPresetCars(Chunk);
	if (!Result || !IsLoadingExtraResource()) return Result;

	PresetCarList* List = (PresetCarList*)_PresetCarList;
	unsigned int Count = *(unsigned int*)(Chunk + 4) / sizeof(PresetCar);
	PresetCar* Presets = (PresetCar*)(Chunk + 8);
	ExtraPresetCars Extra{ Chunk };
	for (unsigned int i = 0; i < Count; i++)
	{
		Hash Name = FEHashUpper(Presets[i].PresetName);
		for (PresetCar* Preset = List->head; Preset != (PresetCar*)List;)
		{
			PresetCar* Next = (PresetCar*)Preset->next;
			if ((Preset < Presets || Preset >= Presets + Count) && FEHashUpper(Preset->PresetName) == Name)
			{
				PresetCar_Unlink(Preset);
				Extra.Replaced.push_back(Preset);
			}
			Preset = Next;
		}
	}
	for (int i = (int)Count - 1; i >= 0; i--) // Keeps their order
	{
		PresetCar_Unlink(&Presets[i]);
		PresetCar_AddHead(&Presets[i]);
	}
	DebugLog("ResourceFiles: %u preset cars from %s (%u replaced)", Count, LoadingResourceFile->FileName, (unsigned int)Extra.Replaced.size());
	ExtraPresetChunks.push_back(std::move(Extra));
	return Result;
}

// The game's unloader empties the whole list: an extra file only takes its own presets out and puts the replaced ones back
int __cdecl UnloaderFEPresetCars_Hook(BYTE* Chunk)
{
	auto Extra = std::find_if(ExtraPresetChunks.begin(), ExtraPresetChunks.end(), [Chunk](const ExtraPresetCars& Entry) { return Entry.Chunk == Chunk; });
	if (Extra == ExtraPresetChunks.end()) return hb_UnloaderFEPresetCars(Chunk);

	unsigned int Count = *(unsigned int*)(Chunk + 4) / sizeof(PresetCar);
	PresetCar* Presets = (PresetCar*)(Chunk + 8);
	for (unsigned int i = 0; i < Count; i++) PresetCar_Unlink(&Presets[i]);
	for (PresetCar* Preset : Extra->Replaced) PresetCar_AddTail(Preset);
	ExtraPresetChunks.erase(Extra);
	return 1;
}

// --- Textures: the game searches the texture packs in the order they were last used, so with two textures of the same hash either can come up.
// An extra file's texture packs are searched first.

struct ExtraTexturePack
{
	BYTE* Chunk;
	void* Pack;
	std::vector<unsigned int> Hashes;
};
static std::vector<ExtraTexturePack> ExtraTexturePacks; // The newest wins
static std::unordered_set<unsigned int> ExtraTextureHashes;

static void UpdateExtraTextureHashes()
{
	ExtraTextureHashes.clear();
	for (const ExtraTexturePack& Extra : ExtraTexturePacks) ExtraTextureHashes.insert(Extra.Hashes.begin(), Extra.Hashes.end());
}

// 0x5183AF
BYTE* __cdecl TexturePack_LoadHeader_Hook(BYTE* Chunk)
{
	BYTE* Header = hb_TexturePack_LoadHeader.fun(Chunk);
	if (!Header || !IsLoadingExtraResource()) return Header;
	void* Pack = *(void**)(Header + TEXTUREPACKHEADER_PACK);
	unsigned int* Index = *(unsigned int**)(Header + TEXTUREPACKHEADER_INDEX);
	if (!Pack || !Index) return Header;
	ExtraTexturePack Extra{ Chunk, Pack };
	int NumTextures = *(int*)((BYTE*)Pack + TEXTUREPACK_NUMTEXTURES);
	for (int i = 0; i < NumTextures; i++) Extra.Hashes.push_back(Index[i * 2]);
	DebugLog("ResourceFiles: %d textures from %s", NumTextures, LoadingResourceFile->FileName);
	ExtraTexturePacks.push_back(std::move(Extra));
	UpdateExtraTextureHashes();
	return Header;
}

// 0x518619
void __cdecl TexturePack_UnloadHeader_Hook(BYTE* Chunk)
{
	auto Extra = std::find_if(ExtraTexturePacks.begin(), ExtraTexturePacks.end(), [Chunk](const ExtraTexturePack& Entry) { return Entry.Chunk == Chunk; });
	if (Extra != ExtraTexturePacks.end())
	{
		ExtraTexturePacks.erase(Extra);
		UpdateExtraTextureHashes();
	}
	hb_TexturePack_UnloadHeader.fun(Chunk);
}

// GetTextureInfo (0x514FA0), every call. The order: the language's own textures, the extra resource files, LanguageTextures.bin, then the game's
// packs, where the last used one wins.
void* __cdecl GetTextureInfo_Hook(unsigned int TextureHash, int ReturnDefault, int IncludeUnloaded)
{
	if (void* TextureInfo = GetLanguageTextureInfo(TextureHash, false)) return TextureInfo;
	if (void* TextureInfo = GetLanguageFontTextureInfo(TextureHash)) return TextureInfo;
	if (!ExtraTextureHashes.empty() && ExtraTextureHashes.count(TextureHash))
	{
		for (auto Extra = ExtraTexturePacks.rbegin(); Extra != ExtraTexturePacks.rend(); ++Extra)
		{
			void* TextureInfo = TexturePack_GetTextureInfo(Extra->Pack, TextureHash);
			if (TextureInfo) return TextureInfo;
		}
	}
	if (void* TextureInfo = GetLanguageTextureInfo(TextureHash, true)) return TextureInfo;
	return hb_GetTextureInfo.fun(TextureHash, ReturnDefault, IncludeUnloaded);
}

void GetTextureInfo_Install()
{
	if (!hb_GetTextureInfo.fun) HookReferences(hb_GetTextureInfo, ADDR(0x514FA0), GetTextureInfo_Hook, GetTextureInfo_Calls);
}

void ExtraResources_Install()
{
	hb_LoadGlobalChunks_BeginLoading.fun = injector::MakeCALL(LOADGLOBALCHUNKS_GLOBALB_BEGINLOADING, LoadGlobalChunks_BeginLoading_Hook, true).get();
	hb_RegionLoader_InGameB_BeginLoading.fun = injector::MakeCALL(REGIONLOADER_INGAMEB_BEGINLOADING, RegionLoader_InGameB_BeginLoading_Hook, true).get();
	hb_RegionLoader_InGameB_Unload.fun = injector::MakeCALL(REGIONLOADER_INGAMEB_UNLOAD, RegionLoader_InGameB_Unload_Hook, true).get();
	hb_FrontEnd_FrontB2_BeginLoading.fun = injector::MakeCALL(FRONTEND_FRONTB2_BEGINLOADING, FrontEnd_FrontB2_BeginLoading_Hook, true).get();
	hb_FrontEnd_Unload.fun = injector::MakeCALL(FRONTEND_UNLOAD, FrontEnd_Unload_Hook, true).get();
	hb_TexturePack_LoadHeader.fun = injector::MakeCALL(TEXTUREPACKLOADER_LOADHEADER, TexturePack_LoadHeader_Hook, true).get();
	hb_TexturePack_UnloadHeader.fun = injector::MakeCALL(TEXTUREPACKUNLOADER_UNLOADHEADER, TexturePack_UnloadHeader_Hook, true).get();
	GetTextureInfo_Install();
	hb_ResourceFile_LoadResource.fun = injector::MakeCALL(SERVICERESOURCELOADING_LOAD, ResourceFile_LoadResource_Hook, true).get();

	hb_LoaderAnimDirectory = injector::ReadMemory<decltype(hb_LoaderAnimDirectory)>(CHUNKLOADER_ANIMDIRECTORY, true);
	injector::WriteMemory<void*>(CHUNKLOADER_ANIMDIRECTORY, LoaderAnimDirectory_Hook, true);
	hb_UnloaderAnimDirectory = injector::ReadMemory<decltype(hb_UnloaderAnimDirectory)>(CHUNKUNLOADER_ANIMDIRECTORY, true);
	injector::WriteMemory<void*>(CHUNKUNLOADER_ANIMDIRECTORY, UnloaderAnimDirectory_Hook, true);
	hb_LoaderFEPresetCars = injector::ReadMemory<decltype(hb_LoaderFEPresetCars)>(CHUNKLOADER_PRESETCARS, true);
	injector::WriteMemory<void*>(CHUNKLOADER_PRESETCARS, LoaderFEPresetCars_Hook, true);
	hb_UnloaderFEPresetCars = injector::ReadMemory<decltype(hb_UnloaderFEPresetCars)>(CHUNKUNLOADER_PRESETCARS, true);
	injector::WriteMemory<void*>(CHUNKUNLOADER_PRESETCARS, UnloaderFEPresetCars_Hook, true);
}

// --- <Language>_JAILBREAK.BIN
static ResourceFile* JailbreakLanguageFile = nullptr;
static int JailbreakLanguage = -1; // The language JailbreakLanguageFile is for
static StringTableEntry* JailbreakStrings = nullptr;
static int NumJailbreakStrings = 0;
static DWORD SearchStringTable_Original = _SearchStringTableFunction;

const char* SearchJailbreakLanguageFile(Hash StringHash)
{
	if (!JailbreakStrings) return nullptr;
	StringTableEntry* End = JailbreakStrings + NumJailbreakStrings;
	StringTableEntry* Found = std::lower_bound(JailbreakStrings, End, StringHash, [](const StringTableEntry& Entry, Hash Value) { return Entry.StringHash < Value; });
	return Found != End && Found->StringHash == StringHash ? Found->String : nullptr;
}

static const char* __cdecl ReplaceEmptyString(Hash StringHash, const char* Empty)
{
	const char* Subtitle = FallbackToEnglishSubs ? GetEnglishSubtitle(StringHash) : nullptr;
	return Subtitle ? Subtitle : Empty;
}

// SearchStringTable (0x526550), every call: the Jailbreak strings first, and the English subtitles for empty ones
void __declspec(naked) SearchStringTable_Hook()
{
	_asm
	{
		push ecx
		push edx
		push edx
		call SearchJailbreakLanguageFile
		add esp, 4
		pop edx
		pop ecx
		test eax, eax
		jnz Found
		call dword ptr [SearchStringTable_Original]
		test eax, eax
		jz Done

	Found:
		cmp byte ptr [eax], 0
		jne Done
		push ecx
		push edx
		push eax
		push edx
		call ReplaceEmptyString
		add esp, 8
		pop edx
		pop ecx

	Done:
		retn
	}
}

static ResourceFile* LoadLanguageFile(const char* FileName, char Wait)
{
	ResourceFile* File = nullptr;
	int WaitArg = Wait;
	_asm
	{
		push edi
		mov edi, FileName
		push WaitArg
		mov eax, _LoadLanguageFile
		call eax
		add esp, 4
		pop edi
		mov File, eax
	}
	return File;
}

static std::string GetJailbreakLanguageFileName()
{
	return GetExtraLanguageFileName(GetLanguageName(*(int*)_CurrentLanguage), LANGUAGEFILE_SUFFIX_JAILBREAK);
}

// LoadLanguageResources (0x526290), every call: ours unloads before <Language>_GLOBAL.BIN and loads after it
void* __cdecl LoadLanguageResources_Hook(char Global, char FrontEnd, char InGame, char Wait)
{
	// SetLanguage (0x532E60) unloads <Language>_GLOBAL.BIN itself, then loads the new language's: ours goes with it
	if (JailbreakLanguageFile && (!Global || JailbreakLanguage != *(int*)_CurrentLanguage))
	{
		UnloadLanguageFile(JailbreakLanguageFile);
		JailbreakLanguageFile = nullptr;
	}

	void* Result = hb_LoadLanguageResources.fun(Global, FrontEnd, InGame, Wait);

	if (Global && !JailbreakLanguageFile)
	{
		std::string FileName = GetJailbreakLanguageFileName();
		if (!FileName.empty() && bFileExists(FileName.c_str()))
		{
			DebugLog("ResourceFiles: loading %s", FileName.c_str());
			JailbreakLanguageFile = LoadLanguageFile(FileName.c_str(), Wait);
			JailbreakLanguage = *(int*)_CurrentLanguage;
		}
		else DebugLog("ResourceFiles: %s not found", FileName.c_str());
	}
	return Result;
}

static bool IsJailbreakLanguageChunk(BYTE* Chunk)
{
	LanguageChunk* Language = (LanguageChunk*)Chunk;
	return Language->ID == BCHUNK_LANGUAGE && !_stricmp(Language->Name, LANGUAGECHUNK_NAME_JAILBREAK);
}

// 0x9D5F5C (bChunk loader list): the game would put it in the FrontEnd / InGame table
int __cdecl LoaderLanguage_Hook(BYTE* Chunk)
{
	if (!IsJailbreakLanguageChunk(Chunk)) return hb_LoaderLanguage(Chunk);

	LanguageChunk* Language = (LanguageChunk*)Chunk;
	BYTE* Data = (BYTE*)&Language->NumStrings;
	StringTableEntry* Table = (StringTableEntry*)(Data + Language->TableOffset);
	const char* Strings = (const char*)(Data + Language->StringsOffset);
	for (int i = 0; i < Language->NumStrings; i++) Table[i].String = Strings + (DWORD)Table[i].String;
	NumJailbreakStrings = Language->NumStrings;
	JailbreakStrings = Table;
	DebugLog("ResourceFiles: %d strings in the Jailbreak language chunk", NumJailbreakStrings);
	return 1;
}

// 0x9D5FBC (bChunk unloader list)
int __cdecl UnloaderLanguage_Hook(BYTE* Chunk)
{
	if (!IsJailbreakLanguageChunk(Chunk)) return hb_UnloaderLanguage(Chunk);

	JailbreakStrings = nullptr;
	NumJailbreakStrings = 0;
	return 1;
}

void JailbreakLanguageFile_Install()
{
	hb_LoaderLanguage = injector::ReadMemory<int(__cdecl*)(BYTE*)>(CHUNKLOADER_LANGUAGE, true);
	injector::WriteMemory<void*>(CHUNKLOADER_LANGUAGE, LoaderLanguage_Hook, true);
	hb_UnloaderLanguage = injector::ReadMemory<int(__cdecl*)(BYTE*)>(CHUNKUNLOADER_LANGUAGE, true);
	injector::WriteMemory<void*>(CHUNKUNLOADER_LANGUAGE, UnloaderLanguage_Hook, true);
	HookReferences(hb_LoadLanguageResources, ADDR(0x526290), LoadLanguageResources_Hook, LoadLanguageResources_Calls);
}

void StringTable_Install()
{
	HookReferences(hb_SearchStringTable, _SearchStringTableFunction, SearchStringTable_Hook, SearchStringTable_Calls);
	SearchStringTable_Original = (DWORD)hb_SearchStringTable.fun;
}

// Time formatter (0x6464E0, Timer::PrintToString 0x6468B0), times under an hour: GVR's code writes the digits at "0:00.00"'s places (one minute digit),
// but the templates for the other languages have two minute digits ("00:00,00"), so their separators were overwritten and a '0' or '-' stayed in.
// The same separators at "0:00.00"'s places:
static const char* const TimeTemplates[][2] =
{
	{ "0:00,00", "-:--,--" }, // Languages 2, 5, 9, 17
	{ "0.00,00", "-.--,--" }, // Languages 6, 7, 18
	{ "0:00:00", "-:--:--" }, // Language 8
};
static const DWORD TimeTemplateMovs[][2] = // mov esi, offset Template: imm32 at +1
{
	{ ADDR(0x64663C), ADDR(0x646643) },
	{ ADDR(0x646653), ADDR(0x64665A) },
	{ ADDR(0x64666A), ADDR(0x646671) },
};

static const float LanguageSelectTimeout = FLT_MAX; // Waits for a choice

void LanguageSelect_Install()
{
	injector::WriteMemory<const float*>(BOOTFLOW_LANGUAGESELECT_TIMEOUT, &LanguageSelectTimeout, true);

	for (int i = 0; i < 3; i++)
		for (int j = 0; j < 2; j++)
			injector::WriteMemory<const char*>(TimeTemplateMovs[i][j] + 1, TimeTemplates[i][j], true);

	injector::MakeCALL(MEMCARDMANAGER_LOADLOCALE_GETLANGUAGENAME, MemcardManager_GetLanguageName_Hook, true);
	injector::MakeCALL(BOOTFLOW_SHOWLANGUAGESELECT, BuildRegion_ShowLanguageSelect_Hook, true);
	injector::MakeCALL(LANGUAGESELECTSCREEN_ISLANGUAGEAVAILABLE, BuildRegion_IsLanguageAvailable_Hook, true);
	hb_LanguageSelectScreen_VectorScrollerMenu.fun = injector::MakeCALL(LANGUAGESELECTSCREEN_VECTORSCROLLERMENU, LanguageSelectScreen_VectorScrollerMenu_Hook, true).get();
}
