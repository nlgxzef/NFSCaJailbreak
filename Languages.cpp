#include "stdafx.h"
#include "Languages.h"
#include "CustomStrings.h"
#include "DebugLog.h"
#include "InGameFunctions.h"
#include "Settings.h"
#include "VideoSettings.h"
#include "FEBootFlowStateManager.h"
#include "FEOptionsStateManager.h"
#include "MoviePlayer.h"
#include "Helpers.h"
#include "ScreenPrintf.h"
#include "BuildRegion.h"
#include "DALOptions.h"
#include "FEngFont.h"
#include "LanguageSelectScreen.h"
#include "MemcardManager.h"
#include "Speech.h"
#include "SubTitler.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <list>
#include <map>
#include <vector>


static std::list<Language> Languages; // Info, Format and the names are used by pointer
static std::vector<LanguageInfo> LanguageTable; // Copies of their Info, for the game
static std::map<std::string, unsigned int> LanguageFiles; // Upper case file name without LANGUAGES\ -> size

static const char* const LanguageFileSuffixes[] = { "_GLOBAL.BIN", "_FRONTEND.BIN", "_INGAME.BIN", LANGUAGEFILE_SUFFIX_JAILBREAK };
#define LANGUAGEFILE_GLOBAL 0
#define LANGUAGEFILE_FRONTEND 1
#define LANGUAGEFILE_INGAME 2
#define LANGUAGEFILE_JAILBREAK 3
#define NUM_LANGUAGEFILES 4
#define NUM_GAMELANGUAGEFILES 3 // Without _JAILBREAK.BIN

// Languages the game's code knows without having them in the arcade's table
static const struct { const char* Name; int ID; } KnownLanguages[] =
{
	{ "KOREAN", eLANGUAGE_KOREAN },
	{ "CHINESE_TRAD", eLANGUAGE_CHINESE_TRAD },
	{ "CHINESE_SIMP", eLANGUAGE_CHINESE_SIMP },
	{ "JAPANESE", eLANGUAGE_JAPANESE },
	{ "RUSSIAN", eLANGUAGE_RUSSIAN },
	{ "THAI", eLANGUAGE_THAI },
	{ "LARGEST", eLANGUAGE_LARGEST },
	{ "LABELS", eLANGUAGE_LABELS },
};

// The same languages have other names in the memcard and credits folders
static const struct { int ID; const char* MemcardName; const char* CreditsName; } OtherFileNames[] =
{
	{ eLANGUAGE_CHINESE_TRAD, "TRADITIONAL_CHINESE", "CHINESE" },
	{ eLANGUAGE_CHINESE_SIMP, "SIMPLIFIED_CHINESE", "CHINESE" },
};

// The online service's agreements, the game has these files but doesn't read them
#define LICENSEAGREEMENT_ENGLISH "agree.eng"
static const struct { int ID; const char* FileName; } LicenseAgreements[] =
{
	{ eLANGUAGE_FRENCH, "agree.fre" },
	{ eLANGUAGE_GERMAN, "agree.ger" },
	{ eLANGUAGE_ITALIAN, "agree.ita" },
	{ eLANGUAGE_SPANISH, "agree.spa" },
	{ eLANGUAGE_MEXICAN, "agree.spa" },
	{ eLANGUAGE_DUTCH, "agree.dut" },
	{ eLANGUAGE_SWEDISH, "agree.swe" },
	{ eLANGUAGE_KOREAN, "agree.kor" },
	{ eLANGUAGE_CHINESE_TRAD, "agree.chi" }, // Traditional
	{ eLANGUAGE_CHINESE_SIMP, "agree.chi" },
};

// The current language's formats, the game's code reads these
static int CurrentMetricUnits = 0;
static int CurrentSubtitles = 0;
static char TimeFormatLong[] = "00:00:00"; // Hours, minutes, seconds
static char TimeFormatLongEmpty[] = "--:--:--";
static char TimeFormatShort[] = "0:00.00"; // Minutes, seconds, hundredths
static char TimeFormatShortEmpty[] = "-:--.--";

static std::string ToUpper(std::string Text)
{
	for (char& c : Text) c = (char)toupper((unsigned char)c);
	return Text;
}

Language* FindLanguage(int ID)
{
	for (auto& Lang : Languages)
	{
		if (Lang.Info.Language == ID) return &Lang;
	}
	return nullptr;
}

static Language* FindLanguage(const std::string& Name)
{
	for (auto& Lang : Languages)
	{
		if (Lang.Name == Name) return &Lang;
	}
	return nullptr;
}

std::string GetExtraLanguageFileName(const char* LanguageName, const char* Suffix)
{
	std::string Name = ToUpper(LanguageName);
	if (LoadAnyLanguage && !LanguageFiles.count(Name + Suffix)) Name = "ENGLISH";
	return LANGUAGE_FOLDER + Name + Suffix;
}

// --- Formats
static void SetDefaultFormat(Language& Lang)
{
	int ID = Lang.Info.Language;
	LanguageFormat& Format = Lang.Format;

	if (Lang.Info.NumberFormat) Format.Number = *Lang.Info.NumberFormat;
	else if (ID == eLANGUAGE_RUSSIAN) Format.Number = { ',', ' ', 3, 0 };
	else Format.Number = { '.', ',', 3, 0 };

	// The time formatter's templates
	Format.HourSeparator = ':';
	Format.MinuteSeparator = ':';
	Format.SecondSeparator = '.';
	switch (ID)
	{
	case eLANGUAGE_GERMAN:
	case eLANGUAGE_DUTCH:
	case eLANGUAGE_POLISH:
	case eLANGUAGE_RUSSIAN:
		Format.SecondSeparator = ',';
		break;
	case eLANGUAGE_CZECH:
		Format.HourSeparator = '.';
		Format.SecondSeparator = ',';
		break;
	case eLANGUAGE_SWEDISH:
	case eLANGUAGE_DANISH:
	case eLANGUAGE_FINNISH:
		Format.HourSeparator = '.';
		Format.MinuteSeparator = '.';
		Format.SecondSeparator = ',';
		break;
	case eLANGUAGE_HUNGARIAN:
		Format.SecondSeparator = ':';
		break;
	}

	Format.Textures = LANGUAGETEXTURES_DEFAULT_NAME;
	Format.LicenseAgreement = LICENSEAGREEMENT_ENGLISH;
	for (auto& License : LicenseAgreements)
	{
		if (License.ID == ID) Format.LicenseAgreement = License.FileName;
	}
	if (ID == eLANGUAGE_MEXICAN) Format.MovieLanguage = "spanish"; // The game does this too

	Format.MetricUnits = ID != eLANGUAGE_ENGLISH;
	Format.Subtitles = ID != eLANGUAGE_ENGLISH;
	Format.ShowInLanguageSelect = ID != eLANGUAGE_LARGEST && ID != eLANGUAGE_LABELS; // Made for testing
}

// mINI has taken off the comment, the spaces around the value and its quotes
static bool ReadText(mINI::INIStructure& Ini, const char* Section, const char* Key, std::string& Result)
{
	if (!Ini.has(Section) || !Ini[Section].has(Key)) return false;
	Result = Ini[Section][Key];
	return true;
}

static void ReadSeparator(mINI::INIStructure& Ini, const char* Key, char& Separator)
{
	std::string Text;
	if (ReadText(Ini, "Format", Key, Text) && Text.size() == 1) Separator = Text[0];
}

static void ReadFormat(Language& Lang)
{
	std::string FileName = LANGUAGE_FOLDER + Lang.Name + LANGUAGE_INI_EXTENSION;
	std::string Path = (GameDirectory / FileName).string();
	if (!DoesFileExist(Path.c_str())) return;

	mINI::INIFile File(Path);
	mINI::INIStructure Ini;
	if (!File.read(Ini)) return;

	LanguageFormat& Format = Lang.Format;
	ReadText(Ini, "Language", "Name", Format.Name);
	Format.ShowInLanguageSelect = mINI_ReadInteger(Ini, "Language", "ShowInLanguageSelect", Format.ShowInLanguageSelect) != 0;
	Format.Subtitles = mINI_ReadInteger(Ini, "Language", "Subtitles", Format.Subtitles) != 0;

	ReadText(Ini, "Files", "LicenseAgreement", Format.LicenseAgreement);
	ReadText(Ini, "Files", "Textures", Format.Textures);
	ReadText(Ini, "Files", "MovieLanguage", Format.MovieLanguage);
	ReadText(Ini, "Files", "MovieRegion", Format.MovieRegion);

	ReadSeparator(Ini, "DecimalSeparator", Format.Number.Decimal);
	Format.Number.Grouping = (char)std::clamp(mINI_ReadInteger(Ini, "Format", "DigitGrouping", Format.Number.Grouping), 0, 9);
	std::string Thousands;
	if (ReadText(Ini, "Format", "ThousandsSeparator", Thousands))
	{
		if (Thousands.empty()) Format.Number.Grouping = 0;
		else if (Thousands.size() == 1) Format.Number.Thousands = Thousands[0];
	}
	ReadSeparator(Ini, "HourSeparator", Format.HourSeparator);
	ReadSeparator(Ini, "MinuteSeparator", Format.MinuteSeparator);
	ReadSeparator(Ini, "SecondSeparator", Format.SecondSeparator);
	Format.MetricUnits = mINI_ReadInteger(Ini, "Format", "SpeedUnits", Format.MetricUnits) != 0;
	DebugLog("Languages: read %s", FileName.c_str());
}

static void ApplyFormat(int ID)
{
	Language* Lang = FindLanguage(ID);
	if (!Lang) return;

	const LanguageFormat& Format = Lang->Format;
	CurrentMetricUnits = Format.MetricUnits;
	CurrentSubtitles = Format.Subtitles;
	TimeFormatLong[2] = TimeFormatLongEmpty[2] = Format.HourSeparator;
	TimeFormatLong[5] = TimeFormatLongEmpty[5] = Format.MinuteSeparator;
	TimeFormatShort[1] = TimeFormatShortEmpty[1] = Format.MinuteSeparator;
	TimeFormatShort[4] = TimeFormatShortEmpty[4] = Format.SecondSeparator;
}

// 0x532F9B (SetCurrentLanguage), call to 0x455900: the number format is from the language table. The speed units are set after this.
char __cdecl bPrintfSetLocaleInfo_Hook(char Decimal, char Thousands, char Grouping)
{
	ApplyFormat(*(int*)_CurrentLanguage);
	return hb_bPrintfSetLocaleInfo.fun(Decimal, Thousands, Grouping);
}

// 0x493AAA (DALOptions::GetDefaultInt): 0 = MPH, others = KM/H
int __cdecl SpeedUnits_GetCurrentLanguage_Hook()
{
	return CurrentMetricUnits;
}

// 0x6464F9 (time formatter): always the default templates, which are ours
int __cdecl TimeFormat_GetCurrentLanguage_Hook()
{
	return eLANGUAGE_ENGLISH;
}

// --- Language table
static LanguageInfo* __cdecl GetLanguageInfo_Hook(int ID)
{
	for (auto& Info : LanguageTable)
	{
		if (Info.Language == ID) return &Info;
	}
	return &LanguageTable[0];
}

static const char* __cdecl GetLanguageName_Hook(int ID)
{
	Language* Lang = FindLanguage(ID);
	return Lang ? Lang->Name.c_str() : "UNKNOWN";
}

bool IsLanguageAvailable(int ID)
{
	Language* Lang = FindLanguage(ID);
	if (!Lang || !Lang->Format.ShowInLanguageSelect) return false;
	return Lang->HasFiles;
}

static void FindLanguageFiles()
{
	WIN32_FIND_DATAA Data;
	std::string Files = (GameDirectory / LANGUAGE_FOLDER "*.BIN").string(); // The ASI loader sets the current folder to scripts while it loads us
	HANDLE Find = FindFirstFileA(Files.c_str(), &Data);
	if (Find == INVALID_HANDLE_VALUE)
	{
		DebugLog("Languages: no files found (%s)", Files.c_str());
		return;
	}
	do
	{
		std::string FileName = ToUpper(Data.cFileName);
		if (!(Data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && Data.nFileSizeLow && FileName.ends_with(".BIN")) LanguageFiles[FileName] = Data.nFileSizeLow; // *.BIN also finds .BIN.* files
	}
	while (FindNextFileA(Find, &Data));
	FindClose(Find);
}

static void AddLanguages()
{
	for (LanguageInfo* Info = (LanguageInfo*)_LanguageInfos; Info < (LanguageInfo*)_CurrentLanguage; Info++)
	{
		Language& Lang = Languages.emplace_back();
		Lang.Info = *Info;
		Lang.Name = Info->Name;
		Lang.IsDefault = true;
	}

	if (LoadAnyLanguage)
	{
		int NextID = eLANGUAGE_MAX;
		for (auto& File : LanguageFiles) // In the order of their names
		{
			for (const char* Suffix : LanguageFileSuffixes)
			{
				if (!File.first.ends_with(Suffix)) continue;

				std::string Name = File.first.substr(0, File.first.size() - strlen(Suffix));
				if (Name.empty() || FindLanguage(Name)) break;
				if (Name.size() > LANGUAGE_NAME_MAX || NextID >= eLANGUAGE_LIMIT)
				{
					DebugLog("Languages: %s skipped, %s", Name.c_str(), NextID >= eLANGUAGE_LIMIT ? "too many languages" : "its name is too long");
					break;
				}

				int ID = -1;
				for (auto& Known : KnownLanguages)
				{
					if (Name == Known.Name) ID = Known.ID;
				}
				if (ID < 0) ID = NextID++;

				Language& Lang = Languages.emplace_back();
				Lang.Info = {};
				Lang.Info.Language = ID;
				Lang.Info.Textures = Languages.front().Info.Textures; // The same in every language
				Lang.Name = Name;
				break;
			}
		}
	}

	for (auto& Lang : Languages)
	{
		SetDefaultFormat(Lang);
		if (LanguageFormats) ReadFormat(Lang);

		// The default languages need all of the game's files, their _JAILBREAK.BIN comes with this mod. One file is enough for the others.
		int NumFiles = 0;
		for (int i = LANGUAGEFILE_GLOBAL; i <= LANGUAGEFILE_INGAME; i++) NumFiles += LanguageFiles.count(Lang.Name + LanguageFileSuffixes[i]);
		if (Lang.IsDefault) Lang.HasFiles = NumFiles == NUM_GAMELANGUAGEFILES || Lang.Info.Language == eLANGUAGE_ENGLISH; // The game can't run without English
		else Lang.HasFiles = NumFiles || LanguageFiles.count(Lang.Name + LanguageFileSuffixes[LANGUAGEFILE_JAILBREAK]);
		for (int i = LANGUAGEFILE_GLOBAL; i <= LANGUAGEFILE_INGAME; i++) Lang.Files[i] = GetExtraLanguageFileName(Lang.Name.c_str(), LanguageFileSuffixes[i]);

		Lang.Info.Name = Lang.Name.c_str();
		Lang.Info.GlobalFile = Lang.Files[LANGUAGEFILE_GLOBAL].c_str();
		Lang.Info.FrontEndFile = Lang.Files[LANGUAGEFILE_FRONTEND].c_str();
		Lang.Info.InGameFile = Lang.Files[LANGUAGEFILE_INGAME].c_str();
		Lang.Info.NumberFormat = &Lang.Format.Number;
		LanguageTable.push_back(Lang.Info);

		if (Lang.HasFiles) DebugLog("Languages: %s (%d), %s, %s, %s", Lang.Name.c_str(), Lang.Info.Language, Lang.Info.GlobalFile, Lang.Info.FrontEndFile, Lang.Info.InGameFile);
	}
}

// The game keeps the language files in a memory pool of their own. The files that don't fit go to the main pool.
static unsigned int GetLanguageFilesSize()
{
	auto GetSize = [](const std::string& FileName)
	{
		auto File = LanguageFiles.find(FileName.substr(strlen(LANGUAGE_FOLDER)));
		return File != LanguageFiles.end() ? (File->second + 0xFF) & ~0x7F : 0; // With the allocation's header and alignment
	};

	unsigned int Result = 0;
	for (auto& Lang : Languages)
	{
		if (!Lang.HasFiles) continue;
		unsigned int Size = GetSize(Lang.Files[LANGUAGEFILE_GLOBAL]) + max(GetSize(Lang.Files[LANGUAGEFILE_FRONTEND]), GetSize(Lang.Files[LANGUAGEFILE_INGAME]));
		if (ExtraLanguageFile) Size += GetSize(GetExtraLanguageFileName(Lang.Name.c_str(), LANGUAGEFILE_SUFFIX_JAILBREAK));
		Result = max(Result, Size);
	}
	return Result;
}

// --- Language textures
struct LanguageTexturePack
{
	std::string FileName; // Empty = not loaded
	void* Pack = nullptr; // TexturePack*
	std::vector<Hash> Textures; // Kept loaded by us
	std::vector<BYTE> Data; // The file, the fonts use it
	std::vector<FEngFont*> Fonts;
	std::vector<void*> FontChunks;
};
static LanguageTexturePack OwnTextures; // The current language's
static LanguageTexturePack DefaultTextures; // LanguageTextures.bin

static std::vector<BYTE> ReadBinaryFile(const std::filesystem::path& Path);

static eStreamingPack* FindStreamingPack(const std::string& FileName)
{
	if (FileName.empty()) return nullptr;
	eStreamingPack* Pack = eStreamPackLoader_GetLoadedStreamingPack((void*)_eStreamingTexturePackLoader, FileName.c_str());
	return Pack && Pack->HeaderLoaded && Pack->pTexturePackHeader ? Pack : nullptr;
}

// The game streams a texture from the first pack in its list that has it, and unloads it the same way
static void MoveLanguageTexturePacksToFront()
{
	for (LanguageTexturePack* Textures : { &DefaultTextures, &OwnTextures })
	{
		eStreamingPack* Pack = FindStreamingPack(Textures->FileName);
		Textures->Pack = Pack ? Pack->pTexturePackHeader->pTexturePack : nullptr;
	}
}

void* GetLanguageTextureInfo(Hash TextureHash, bool Default)
{
	void* Pack = Default ? DefaultTextures.Pack : OwnTextures.Pack;
	return Pack ? TexturePack_GetTextureInfo(Pack, TextureHash) : nullptr;
}

// Another file's texture wouldn't match the font's glyphs
void* GetLanguageFontTextureInfo(Hash TextureHash)
{
	for (FEngFont* Font : DefaultTextures.Fonts)
	{
		if (Font->TextureNameHash == TextureHash) return GetLanguageTextureInfo(TextureHash, true);
	}
	return nullptr;
}

// --- Language fonts
static void UnlinkFonts(const LanguageTexturePack& Textures)
{
	for (FEngFont* Font : Textures.Fonts)
	{
		Font->Prev->Next = Font->Next;
		Font->Next->Prev = Font->Prev;
	}
}

static void LinkFontsToFront(const LanguageTexturePack& Textures)
{
	FEngFont* Head = (FEngFont*)_FEngFonts;
	for (FEngFont* Font : Textures.Fonts)
	{
		Font->Next = Head->Next;
		Font->Prev = Head;
		Head->Next->Prev = Font;
		Head->Next = Font;
	}
}

// The last loaded font is the first in the list, so the ones in <Language>_GLOBAL.BIN would win over ours
int __cdecl LoaderFEngFont_Hook(void* Chunk)
{
	UnlinkFonts(OwnTextures);
	UnlinkFonts(DefaultTextures);
	int Result = hb_LoaderFEngFont(Chunk);
	LinkFontsToFront(DefaultTextures);
	LinkFontsToFront(OwnTextures);
	return Result;
}

// The unloader takes the first font with the name, which would be ours instead of the game's
int __cdecl UnloaderFEngFont_Hook(void* Chunk)
{
	UnlinkFonts(OwnTextures);
	UnlinkFonts(DefaultTextures);
	int Result = hb_UnloaderFEngFont(Chunk);
	LinkFontsToFront(DefaultTextures);
	LinkFontsToFront(OwnTextures);
	return Result;
}

static void FindFontChunks(LanguageTexturePack& Textures)
{
	Textures.Data = ReadBinaryFile(GameDirectory / Textures.FileName);
	for (size_t Offset = 0; Offset + sizeof(bChunk) <= Textures.Data.size();)
	{
		bChunk* Chunk = (bChunk*)&Textures.Data[Offset];
		Offset += sizeof(bChunk);
		if (Chunk->Size > Textures.Data.size() - Offset) break;
		if (Chunk->ID == BCHUNK_FENGFONT && Chunk->Size > FENGFONTCHUNK_DATA + sizeof(RealFontOldFont)) Textures.FontChunks.push_back(Chunk);
		Offset += Chunk->Size;
	}
	if (Textures.FontChunks.empty()) std::vector<BYTE>().swap(Textures.Data);
}

// The pack is loaded. The game only streams its own list of names and unloads FONT_NFS_TITLE in races, then another file's texture would be
// used with the language's glyphs. So all of a language's own textures stay loaded, and the ones that the default pack has a font for.
static void LoadTexturesAndFonts(LanguageTexturePack& Textures, bool AllTextures)
{
	FindFontChunks(Textures);

	if (eStreamingPack* Pack = FindStreamingPack(Textures.FileName))
	{
		for (int i = 0; i < Pack->StreamingEntryNumEntries; i++)
		{
			Hash TextureHash = Pack->StreamingEntryTable[i].NameHash;
			bool Load = AllTextures;
			for (void* Chunk : Textures.FontChunks)
			{
				const char* TextureName = (const char*)Chunk + sizeof(bChunk) + 256;
				if (FEHashUpper(TextureName) == TextureHash) Load = true;
			}
			if (Load) Textures.Textures.push_back(TextureHash);
		}
		MoveLanguageTexturePacksToFront(); // It stays there, all of them are in it
		for (size_t i = 0; i < Textures.Textures.size(); i += LANGUAGETEXTURES_LOAD_MAX)
		{
			hb_LanguageTextures_Load.fun(&Textures.Textures[i], (int)min(Textures.Textures.size() - i, (size_t)LANGUAGETEXTURES_LOAD_MAX), nullptr, nullptr, 0, 0);
			hb_LanguageTextures_Wait.fun(Textures.FileName.c_str());
		}
	}
	MoveLanguageTexturePacksToFront();

	for (void* Chunk : Textures.FontChunks)
	{
		hb_LoaderFEngFont(Chunk);
		FEngFont* Font = ((FEngFont*)_FEngFonts)->Next;
		Font->Prev->Next = Font->Next;
		Font->Next->Prev = Font->Prev;
		Textures.Fonts.push_back(Font);
		DebugLog("Languages: font %s from %s", Font->FontName, Textures.FileName.c_str());
	}
	LinkFontsToFront(Textures);
}

static void UnloadTexturesAndFonts(LanguageTexturePack& Textures)
{
	// Each one is the first font with its name when its turn comes
	UnlinkFonts(OwnTextures);
	UnlinkFonts(DefaultTextures);
	LinkFontsToFront(Textures);
	for (size_t i = Textures.FontChunks.size(); i-- > 0;) hb_UnloaderFEngFont(Textures.FontChunks[i]);
	Textures.Fonts.clear();
	Textures.FontChunks.clear();
	LinkFontsToFront(DefaultTextures); // The own ones always unload first

	LanguageTextures_Unload_Hook(Textures.Textures.data(), (int)Textures.Textures.size());
	Textures.Textures.clear();
	std::vector<BYTE>().swap(Textures.Data);
}

static void UnloadOwnTexturePack()
{
	if (OwnTextures.FileName.empty()) return;
	const char* FileName = OwnTextures.FileName.c_str();
	hb_LanguageTextures_Wait.fun(FileName);
	UnloadTexturesAndFonts(OwnTextures);
	OwnTextures.Pack = nullptr;
	hb_LanguageTextures_UnloadPack.fun(FileName);
	OwnTextures = {}; // After the game is done with the name
}

static void LoadOwnTexturePack(int ID)
{
	Language* Lang = FindLanguage(ID);
	if (!Lang || Lang->Format.Textures.empty() || !_stricmp(Lang->Format.Textures.c_str(), LANGUAGETEXTURES_DEFAULT_NAME)) return;

	OwnTextures.FileName = LANGUAGE_FOLDER + Lang->Format.Textures; // The game keeps the pointer while it's loaded
	const char* FileName = OwnTextures.FileName.c_str();
	if (!bFileExists(FileName) || !eLoadStreamingTexturePack(FileName, nullptr, nullptr, 0))
	{
		DebugLog("Languages: %s not found, %s uses the default one", FileName, Lang->Name.c_str());
		OwnTextures = {};
		return;
	}
	hb_LanguageTextures_Wait.fun(FileName);
	DebugLog("Languages: %s loaded for %s", FileName, Lang->Name.c_str());
	LoadTexturesAndFonts(OwnTextures, true);
}

// 0x5261B7 (InitLocalization): the default pack, before the first language
void __cdecl InitLocalization_WaitForTextures_Hook(const char* FileName)
{
	hb_LanguageTextures_Wait.fun(FileName);
	DefaultTextures.FileName = FileName;
	LoadTexturesAndFonts(DefaultTextures, false);
}

// 0x532F63 (SetCurrentLanguage): the old language's textures are unloaded, the new one's are about to load
void __cdecl SetCurrentLanguage_LoadLanguageResources_Hook(char Global, char FrontEnd, char InGame, char Wait)
{
	UnloadOwnTexturePack();
	LoadOwnTexturePack(*(int*)_CurrentLanguage);
	hb_SetCurrentLanguage_LoadLanguageResources.fun(Global, FrontEnd, InGame, Wait);
}

// One by one: finding a texture moves its pack to the front, so the order has to be set again for the next one
void __cdecl LanguageTextures_Load_Hook(unsigned int* Hashes, int NumHashes, void(__cdecl* Callback)(void*), void* Param, int Pool, int OverflowPool)
{
	for (int i = 0; i < NumHashes; i++)
	{
		if (!Hashes[i]) continue;
		MoveLanguageTexturePacksToFront();
		hb_LanguageTextures_Load.fun(&Hashes[i], 1, Callback, Param, Pool, OverflowPool);
	}
}

int __cdecl LanguageTextures_Unload_Hook(unsigned int* Hashes, int NumHashes)
{
	int Result = 0;
	for (int i = 0; i < NumHashes; i++)
	{
		if (!Hashes[i]) continue;
		MoveLanguageTexturePacksToFront();
		Result = hb_LanguageTextures_Unload.fun(&Hashes[i], 1);
	}
	return Result;
}

// 0x5264BE (LoadLanguageResources)
void __cdecl LanguageTextures_Wait_Hook(const char* FileName)
{
	hb_LanguageTextures_Wait.fun(FileName);
	if (!OwnTextures.FileName.empty()) hb_LanguageTextures_Wait.fun(OwnTextures.FileName.c_str());
}

// 0x5261C5 (CloseLocalization): before their memory pool closes
int __cdecl LanguageTextures_UnloadPack_Hook(const char* FileName)
{
	UnloadOwnTexturePack();
	UnloadTexturesAndFonts(DefaultTextures);
	DefaultTextures = {};
	return hb_LanguageTextures_UnloadPack.fun(FileName);
}

static void LanguageTextures_Install()
{
	hb_SetCurrentLanguage_LoadLanguageResources.fun = injector::MakeCALL(SETCURRENTLANGUAGE_LOADRESOURCES, SetCurrentLanguage_LoadLanguageResources_Hook, true).get();
	for (DWORD Call : LanguageTextures_Load_Calls) hb_LanguageTextures_Load.fun = injector::MakeCALL(Call, LanguageTextures_Load_Hook, true).get();
	for (DWORD Call : LanguageTextures_Unload_Calls) hb_LanguageTextures_Unload.fun = injector::MakeCALL(Call, LanguageTextures_Unload_Hook, true).get();
	hb_LanguageTextures_Wait.fun = injector::MakeCALL(LOADLANGUAGERESOURCES_WAITFORTEXTURES, LanguageTextures_Wait_Hook, true).get();
#ifndef CARBONRELEASE_JUNE
	hb_LanguageTextures_UnloadPack.fun = injector::MakeCALL(CLOSELOCALIZATION_UNLOADTEXTURES, LanguageTextures_UnloadPack_Hook, true).get();
#else // The June exe has no CloseLocalization
	hb_LanguageTextures_UnloadPack.fun = eUnloadStreamingTexturePack;
#endif
	injector::MakeCALL(INITLOCALIZATION_WAITFORTEXTURES, InitLocalization_WaitForTextures_Hook, true);
	hb_LoaderFEngFont = injector::ReadMemory<decltype(hb_LoaderFEngFont)>(CHUNKLOADER_FENGFONT, true);
	injector::WriteMemory<void*>(CHUNKLOADER_FENGFONT, LoaderFEngFont_Hook, true);
	hb_UnloaderFEngFont = injector::ReadMemory<decltype(hb_UnloaderFEngFont)>(CHUNKUNLOADER_FENGFONT, true);
	injector::WriteMemory<void*>(CHUNKUNLOADER_FENGFONT, UnloaderFEngFont_Hook, true);
	GetTextureInfo_Install();
}

// --- Select screen
// Unicode to the game's packed strings, with the characters of the current language's histogram. False if it doesn't have one of them.
static bool PackString(const std::wstring& Text, std::string& Result)
{
	const WORD* Histogram = *(const WORD**)_LanguageHistogram;
	if (Histogram) Histogram += 2; // Starts with a DWORD
	Result.clear();
	for (WORD Character : Text)
	{
		if (Character < 0x80)
		{
			Result += (char)Character;
			continue;
		}
		if (!Histogram) return false;

		// Entries from 0x80 are characters, the ones under it are the page for the next byte
		bool Found = false;
		for (int First = 0x80; First < 0x100 && !Found; First++)
		{
			if (Histogram[First] == Character)
			{
				Result += (char)First;
				Found = true;
			}
		}
		for (int First = 0x80; First < 0x100 && !Found; First++)
		{
			int Page = Histogram[First];
			if (Page == 0 || Page >= 0x80) continue;
			for (int Second = 0x80; Second < 0x100 && !Found; Second++)
			{
				if (Histogram[128 * (Page - 1) + Second] != Character) continue;
				Result += (char)First;
				Result += (char)Second;
				Found = true;
			}
		}
		if (!Found) return false;
	}
	return true;
}

static bool PackString(const std::string& Text, std::string& Result) // UTF-8
{
	wchar_t Wide[64];
	int Length = MultiByteToWideChar(CP_UTF8, 0, Text.c_str(), -1, Wide, _countof(Wide));
	return Length > 1 && PackString(std::wstring(Wide, Length - 1), Result);
}

const char* GetLanguageDisplayName(int ID)
{
	Language* Lang = FindLanguage(ID); // Only with LoadAnyLanguage or LanguageFormats
	if (Lang && !Lang->Format.Name.empty() && PackString(Lang->Format.Name, Lang->PackedName)) return Lang->PackedName.c_str();

	const char* Name = GetLanguageName(ID);
	if (const char* Text = SearchLanguageFiles(FEHashUpper((std::string("LANG_") + Name + "_NO_TRANSLATION").c_str()))) return Text;
	if (!Lang) return Name;
	Lang->PackedName = Lang->Name; // Upper case like the game's names
	std::replace(Lang->PackedName.begin(), Lang->PackedName.end(), '_', ' ');
	return Lang->PackedName.c_str();
}

std::vector<int> GetAvailableLanguages() // In the order of the select screen
{
	std::vector<int> IDs;
	int NumIDs = injector::ReadMemory<BYTE>(LANGUAGESELECTSCREEN_NUMLANGUAGES, true);
	for (int i = 0; i < NumIDs; i++)
	{
		if (BuildRegion_IsLanguageAvailable_Hook(i)) IDs.push_back(i);
	}
	return IDs;
}

int GetNextLanguage(int ID, int Amount)
{
	std::vector<int> IDs = GetAvailableLanguages();
	if (IDs.empty()) return ID;

	auto Current = std::find(IDs.begin(), IDs.end(), ID);
	if (Current == IDs.end()) return IDs.front(); // Not in the list, like Labels
	int Count = (int)IDs.size();
	int Index = ((int)(Current - IDs.begin()) + Amount) % Count;
	return IDs[Index < 0 ? Index + Count : Index];
}

// --- Language at boot
// 0x652260 (LoadGlobalChunks): the registry value can also be a language's file name, like Russian or Chinese_Trad
void LoadCurrentLanguage_Hook()
{
	if (LanguageSelect || InterfaceOptionLanguage)
	{
		std::string Saved = LoadLanguageSetting();
		for (int Available : GetAvailableLanguages())
		{
			if (_stricmp(Saved.c_str(), GetLanguageName(Available))) continue;
			DebugLog("Languages: starting in the saved language, %s", Saved.c_str());
			SetCurrentLanguage(Available);
			return;
		}
	}

	int ID = GetOSLanguage();

	HKEY Key;
	if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, GetRegistryKeyName(), 0, KEY_READ, &Key) == ERROR_SUCCESS)
	{
		char Value[64] = {};
		DWORD Type = 0, Size = sizeof(Value) - 1;
		if (RegQueryValueExA(Key, "Language", NULL, &Type, (BYTE*)Value, &Size) == ERROR_SUCCESS && Type == REG_SZ)
		{
			std::string Name = ToUpper(Value);
			std::replace(Name.begin(), Name.end(), ' ', '_');
			if (Language* Lang = FindLanguage(Name)) ID = Lang->Info.Language;
		}
		RegCloseKey(Key);
	}

	Language* Lang = FindLanguage(ID);
	if (!Languages.empty() && (!Lang || (LoadAnyLanguage && !Lang->HasFiles))) ID = eLANGUAGE_ENGLISH;
	SetCurrentLanguage(ID);
}

// 0x53347E (FEBootFlowStateManager::HandleOptionSelected), and the option
void __cdecl SetAndSaveLanguage(int ID)
{
	SetCurrentLanguage(ID);
	SaveLanguageSetting(GetLanguageName(ID));
}

void SavedLanguage_Install()
{
	injector::MakeCALL(LOADGLOBALCHUNKS_LOADCURRENTLANGUAGE, LoadCurrentLanguage_Hook, true);
	injector::MakeCALL(BOOTFLOW_SELECT_SETCURRENTLANGUAGE, SetAndSaveLanguage, true);
	hb_LanguageSelectScreen_FinishAddingOptions.fun = injector::MakeCALL(LANGUAGESELECTSCREEN_FINISHADDINGOPTIONS, LanguageSelectScreen_FinishAddingOptions_Hook, true).get();
}

// --- English subtitles
// EA's French, German, Italian, Spanish and Russian files have all of the movies' subtitles, but empty.
struct EnglishSubtitle
{
	std::wstring Text;
	std::string Packed; // For PackedLanguage
	int PackedLanguage = eLANGUAGE_NONE;
};
static std::map<Hash, EnglishSubtitle> EnglishSubtitleTexts;

static std::vector<BYTE> ReadBinaryFile(const std::filesystem::path& Path)
{
	std::ifstream File(Path, std::ios::binary);
	return std::vector<BYTE>((std::istreambuf_iterator<char>(File)), std::istreambuf_iterator<char>());
}

// The reverse of PackString, Histogram is the one of the string's file
static std::wstring UnpackString(const char* Text, const WORD* Histogram, size_t HistogramSize)
{
	std::wstring Result;
	for (const BYTE* c = (const BYTE*)Text; *c; c++)
	{
		size_t Index = *c;
		if (Index >= 0x80)
		{
			WORD Entry = Index < HistogramSize ? Histogram[Index] : 0;
			if (Entry && Entry < 0x80) // The page for the next byte
			{
				if (!*++c) break;
				Index = 128 * (Entry - 1) + *c;
				Entry = Index < HistogramSize ? Histogram[Index] : 0;
			}
			if (Entry) Result += (wchar_t)Entry;
		}
		else Result += (wchar_t)Index;
	}
	return Result;
}

static void ReadEnglishSubtitles()
{
	std::error_code Error;
	for (auto& File : std::filesystem::directory_iterator(GameDirectory / SUBTITLE_FOLDER, Error))
	{
		if (_stricmp(File.path().extension().string().c_str(), SUBTITLE_EXTENSION)) continue;
		std::vector<BYTE> Data = ReadBinaryFile(File.path());
		const SubtitleKeyFrame* KeyFrames = (const SubtitleKeyFrame*)Data.data();
		for (size_t i = 0; i < Data.size() / sizeof(SubtitleKeyFrame) && KeyFrames[i].Time != SUBTITLE_END; i++) EnglishSubtitleTexts[KeyFrames[i].StringHash];
	}

	std::vector<BYTE> Data = ReadBinaryFile(GameDirectory / LANGUAGE_FOLDER "ENGLISH_GLOBAL.BIN");
	const WORD* Histogram = nullptr;
	size_t HistogramSize = 0;
	std::vector<const LanguageChunk*> Chunks;
	for (size_t Position = 0; Position + 8 <= Data.size();)
	{
		const LanguageChunk* Chunk = (const LanguageChunk*)&Data[Position];
		if (Chunk->Size > Data.size() - Position - 8) break;
		if (Chunk->ID == BCHUNK_LANGUAGE && Chunk->Size >= sizeof(LanguageChunk)) Chunks.push_back(Chunk);
		if (Chunk->ID == BCHUNK_LANGUAGE_HISTOGRAM && Chunk->Size > 4)
		{
			Histogram = (const WORD*)&Chunk->NumStrings + 2; // Starts with a DWORD
			HistogramSize = (Chunk->Size - 4) / sizeof(WORD);
		}
		Position += 8 + Chunk->Size;
	}

	for (const LanguageChunk* Chunk : Chunks)
	{
		const BYTE* Start = (const BYTE*)&Chunk->NumStrings;
		if (Chunk->TableOffset + Chunk->NumStrings * sizeof(StringTableEntry) > Chunk->Size) continue;
		const StringTableEntry* Table = (const StringTableEntry*)(Start + Chunk->TableOffset);
		for (int i = 0; i < Chunk->NumStrings; i++)
		{
			auto Subtitle = EnglishSubtitleTexts.find(Table[i].StringHash);
			size_t Offset = Chunk->StringsOffset + (DWORD)Table[i].String; // Still an offset, the file isn't loaded by the game
			if (Subtitle != EnglishSubtitleTexts.end() && Offset < Chunk->Size) Subtitle->second.Text = UnpackString((const char*)Start + Offset, Histogram, HistogramSize);
		}
	}
	std::erase_if(EnglishSubtitleTexts, [](const auto& Subtitle) { return Subtitle.second.Text.empty(); });
	DebugLog("Languages: %d English subtitles", (int)EnglishSubtitleTexts.size());
}

const char* GetEnglishSubtitle(Hash StringHash)
{
	static bool IsRead = false;
	if (!IsRead)
	{
		IsRead = true;
		ReadEnglishSubtitles();
	}

	auto Found = EnglishSubtitleTexts.find(StringHash);
	if (Found == EnglishSubtitleTexts.end()) return nullptr;

	EnglishSubtitle& Subtitle = Found->second;
	int ID = *(int*)_CurrentLanguage;
	if (Subtitle.PackedLanguage != ID)
	{
		if (!PackString(Subtitle.Text, Subtitle.Packed))
		{
			std::wstring Text = Subtitle.Text; // With the characters every language has
			for (wchar_t& c : Text)
			{
				if (c == 0x2018 || c == 0x2019 || c == 0x92) c = L'\'';
				else if (c == 0x201C || c == 0x201D) c = L'"';
				else if (c >= 0x80) c = L' ';
			}
			PackString(Text, Subtitle.Packed);
		}
		Subtitle.PackedLanguage = ID;
	}
	return Subtitle.Packed.c_str();
}

// --- License agreement and movies
// UTF-8 or UTF-16 with a byte order mark, UTF-8 without one, or Windows-1252 like most of the game's own files
static std::wstring ReadTextFile(const std::filesystem::path& Path)
{
	std::ifstream File(Path, std::ios::binary);
	std::string Data((std::istreambuf_iterator<char>(File)), std::istreambuf_iterator<char>());
	std::wstring Text;

	if (Data.starts_with("\xFF\xFE"))
	{
		Text.resize((Data.size() - 2) / sizeof(wchar_t));
		memcpy(Text.data(), Data.data() + 2, Text.size() * sizeof(wchar_t));
	}
	else if (!Data.empty())
	{
		if (Data.starts_with("\xEF\xBB\xBF")) Data.erase(0, 3);
		UINT CodePage = CP_UTF8;
		DWORD Flags = MB_ERR_INVALID_CHARS;
		int Length = MultiByteToWideChar(CodePage, Flags, Data.data(), (int)Data.size(), nullptr, 0);
		if (!Length)
		{
			CodePage = 1252;
			Flags = 0;
			Length = MultiByteToWideChar(CodePage, Flags, Data.data(), (int)Data.size(), nullptr, 0);
		}
		Text.resize(Length);
		MultiByteToWideChar(CodePage, Flags, Data.data(), (int)Data.size(), Text.data(), Length);
	}
	std::erase(Text, L'\r');
	std::erase(Text, L'\0');
	return Text;
}

std::wstring GetLicenseAgreement()
{
	Language* Lang = FindLanguage(*(int*)_CurrentLanguage);
	if (!Lang) return {};

	for (const std::string& FileName : { Lang->Format.LicenseAgreement, std::string(LICENSEAGREEMENT_ENGLISH) })
	{
		if (FileName.empty()) continue;
		std::wstring Text = ReadTextFile(GameDirectory / LANGUAGE_FOLDER / FileName);
		if (!Text.empty()) return Text;
		DebugLog("Languages: license agreement " LANGUAGE_FOLDER "%s not found", FileName.c_str());
	}
	return {};
}

void GetMovieSuffixes(std::string& MovieLanguage, std::string& MovieRegion)
{
	Language* Lang = FindLanguage(*(int*)_CurrentLanguage);
	if (!Lang) return;
	if (!Lang->Format.MovieLanguage.empty()) MovieLanguage = Lang->Format.MovieLanguage;
	if (!Lang->Format.MovieRegion.empty()) MovieRegion = Lang->Format.MovieRegion;
}

// --- Memory card messages and credits
const char* GetMemcardLanguageName(int ID)
{
	std::vector<const char*> Names = { GetLanguageName(ID) };
	for (auto& Other : OtherFileNames)
	{
		if (Other.ID == ID) Names.push_back(Other.MemcardName);
	}

	for (const char* Name : Names)
	{
		char FileName[64];
		sprintf_s(FileName, MEMCARDMANAGER_LOCALEFILE_FORMAT, Name);
		if (bFileExists(FileName)) return Name;
		DebugLog("Languages: %s not found", FileName);
	}
	return GetLanguageName(eLANGUAGE_ENGLISH);
}

static const char* GetCreditsLanguageName(int ID)
{
	if (ID == eLANGUAGE_ENGLISH) return nullptr;

	std::vector<const char*> Names = { GetLanguageName(ID) };
	for (auto& Other : OtherFileNames)
	{
		if (Other.ID == ID) Names.push_back(Other.CreditsName);
	}

	for (const char* Name : Names)
	{
		char FileName[64];
		sprintf_s(FileName, "CREDITS\\%s.TXT", Name);
		if (strlen(FileName) < 32 && bFileExists(FileName)) return Name; // The game's buffer
	}
	return nullptr;
}

// 0x5AAFA8, 0x5AAFBD: English if the language has no credits
int __cdecl Credits_GetCurrentLanguage_Hook()
{
	int ID = GetCurrentLanguage();
	return GetCreditsLanguageName(ID) ? ID : eLANGUAGE_ENGLISH;
}

const char* __cdecl Credits_GetLanguageName_Hook(int ID)
{
	const char* Name = GetCreditsLanguageName(ID);
	return Name ? Name : GetLanguageName(eLANGUAGE_ENGLISH);
}

void Languages_Install()
{
	FindLanguageFiles();
	AddLanguages();

	LanguageInfo* Table = LanguageTable.data();
	LanguageInfo* TableEnd = Table + LanguageTable.size();
	for (DWORD Address : { LOADLANGUAGERESOURCES_TABLE, LOADLANGUAGERESOURCES_TABLEINDEX, SETCURRENTLANGUAGE_TABLE, SETCURRENTLANGUAGE_TABLEINDEX, FENGFONT_CONSTRUCTOR_TABLE, FENGFONT_CONSTRUCTOR_TABLEINDEX })
		injector::WriteMemory<LanguageInfo*>(Address, Table, true);
	for (DWORD Address : { LOADLANGUAGERESOURCES_TABLEEND, SETCURRENTLANGUAGE_TABLEEND, FENGFONT_CONSTRUCTOR_TABLEEND })
		injector::WriteMemory<LanguageInfo*>(Address, TableEnd, true);
	injector::MakeJMP(LANGUAGEINFO_GETLANGUAGEINFO, GetLanguageInfo_Hook, true);
	injector::MakeJMP(LANGUAGEINFO_GETLANGUAGENAME, GetLanguageName_Hook, true);
	LanguageTextures_Install();

	if (LoadAnyLanguage)
	{
		int NumIDs = eLANGUAGE_MAX;
		for (auto& Lang : Languages) NumIDs = max(NumIDs, Lang.Info.Language + 1);
		injector::WriteMemory<BYTE>(FENGFONT_CONSTRUCTOR_NUMLANGUAGES, (BYTE)NumIDs, true);
		injector::WriteMemory<BYTE>(LANGUAGESELECTSCREEN_NUMLANGUAGES, (BYTE)NumIDs, true);

		unsigned int PoolSize = GetLanguageFilesSize() + 0x1000;
		if (PoolSize > LANGUAGE_STRINGPOOLSIZE) injector::WriteMemory<DWORD>(INITLOCALIZATION_STRINGPOOLSIZE, PoolSize, true);

		injector::MakeCALL(LOADGLOBALCHUNKS_LOADCURRENTLANGUAGE, LoadCurrentLanguage_Hook, true);
		injector::MakeCALL(MEMCARDMANAGER_LOADLOCALE_GETLANGUAGENAME, MemcardManager_GetLanguageName_Hook, true);
		injector::MakeCALL(CREDITS_GETCURRENTLANGUAGE1, Credits_GetCurrentLanguage_Hook, true);
		injector::MakeCALL(CREDITS_GETCURRENTLANGUAGE2, Credits_GetCurrentLanguage_Hook, true);
		injector::MakeCALL(CREDITS_GETLANGUAGENAME, Credits_GetLanguageName_Hook, true);

		injector::WriteMemory<BYTE>(MENUSCREEN_NORANDOMIZER_JNZ, 0x2A, true); // jnz 0x5591C8: pStringRandomizer = nullptr
		injector::WriteMemory<BYTE>(SPEECH_JAPANESE_INDEX, 0, true);
	}
	hb_LanguageSelectScreen_TextOption.fun = injector::MakeCALL(LANGUAGESELECTSCREEN_TEXTOPTION, LanguageSelectScreen_TextOption_Hook, true).get();

	if (LanguageFormats)
	{
		ApplyFormat(eLANGUAGE_ENGLISH);
		hb_bPrintfSetLocaleInfo.fun = injector::MakeCALL(SETCURRENTLANGUAGE_SETLOCALEINFO, bPrintfSetLocaleInfo_Hook, true).get();
		injector::WriteMemory<int*>(SETCURRENTLANGUAGE_SPEEDUNITS, &CurrentMetricUnits, true);
		injector::MakeCALL(DALOPTIONS_GETDEFAULTINT_SPEEDUNITS, SpeedUnits_GetCurrentLanguage_Hook, true);
		injector::WriteMemory<int*>(SHOULDSHOWSUBTITLES_LANGUAGE, &CurrentSubtitles, true);
		injector::WriteMemory<int*>(SUBTITLER_LANGUAGE1, &CurrentSubtitles, true);
		injector::WriteMemory<int*>(SUBTITLER_LANGUAGE2, &CurrentSubtitles, true);


		hb_OnlineOptions_IsOnline.fun = injector::MakeCALL(ONLINEOPTIONS_ISONLINE, OnlineOptions_IsOnline_Hook, true).get();
		injector::MakeCALL(ONLINEOPTIONS_ACCEPT_ISONLINE, OnlineOptions_IsOnline_Hook, true);
		hb_OnlineOptions_GetTOSText.fun = injector::MakeCALL(ONLINEOPTIONS_ACCEPT_GETTOSTEXT, OnlineOptions_GetTOSText_Hook, true).get();
		hb_OnlineOptions_ShowDialog.fun = injector::MakeCALL(ONLINEOPTIONS_ACCEPT_SHOWDIALOG, OnlineOptions_ShowDialog_Hook, true).get();

		injector::MakeCALL(TIMEFORMAT_GETCURRENTLANGUAGE, TimeFormat_GetCurrentLanguage_Hook, true);
		injector::WriteMemory<char*>(TIMEFORMAT_LONG, TimeFormatLong, true);
		injector::WriteMemory<char*>(TIMEFORMAT_LONG_EMPTY, TimeFormatLongEmpty, true);
		injector::WriteMemory<char*>(TIMEFORMAT_SHORT, TimeFormatShort, true);
		injector::WriteMemory<char*>(TIMEFORMAT_SHORT_EMPTY, TimeFormatShortEmpty, true);
	}

	if (LanguageFormats || FallbackToEnglishMovies != FALLBACKMOVIES_OFF) injector::MakeCALL(GETMOVIEFILENAME_SNPRINTF, GetMovieFileName_SNPrintf_Hook, true);
}
