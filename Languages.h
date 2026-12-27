#pragma once

#include "ResourceFiles.h"
#include "FEObject.h"
#include "CarLoader.h"
#include "Defines.h"
#include "includes\injector\injector.hpp"
#include <string>

// Every language with at least one file in the LANGUAGES folder, and their number, time and unit formats from LANGUAGES\<Language>.ini.
// Based on LEECRYO's NFS Multilingual Support (https://github.com/LEECRYO/NFS_MultilingualSupport), with permission.

// PS3's eLanguages. The arcade only has the ones up to MEXICAN, POLISH and FINNISH in its language table.
enum eLanguages
{
	eLANGUAGE_NONE = -1,
	eLANGUAGE_ENGLISH = 0,
	eLANGUAGE_FRENCH = 1,
	eLANGUAGE_GERMAN = 2,
	eLANGUAGE_ITALIAN = 3,
	eLANGUAGE_SPANISH = 4,
	eLANGUAGE_DUTCH = 5,
	eLANGUAGE_SWEDISH = 6,
	eLANGUAGE_DANISH = 7,
	eLANGUAGE_HUNGARIAN = 8,
	eLANGUAGE_CZECH = 9,
	eLANGUAGE_MEXICAN = 10,
	eLANGUAGE_KOREAN = 11,
	eLANGUAGE_CHINESE_TRAD = 12,
	eLANGUAGE_CHINESE_SIMP = 13,
	eLANGUAGE_JAPANESE = 14,
	eLANGUAGE_RUSSIAN = 15,
	eLANGUAGE_THAI = 16,
	eLANGUAGE_POLISH = 17,
	eLANGUAGE_FINNISH = 18,
	eLANGUAGE_LARGEST = 20, // The longest string of all languages for each label
	eLANGUAGE_LABELS = 21, // The labels themselves
	eLANGUAGE_MAX = 22, // New languages start here
	eLANGUAGE_LIMIT = 127 // The game's loops compare with a signed byte
};

#define LANGUAGE_NAME_MAX 24 // Names go into the game's 64 character file name buffers
#define LANGUAGE_FOLDER "LANGUAGES\\"
#define LANGUAGE_INI_EXTENSION ".ini"

// --- Language table (_LanguageInfos), replaced by ours
#define LANGUAGEINFO_GETLANGUAGEINFO ADDR(0x526080) // LanguageInfo* __cdecl (int), PS3: GetLanguageInfo
#define LANGUAGEINFO_GETLANGUAGENAME ADDR(0x5260C0) // const char* __cdecl (int)
#define LOADLANGUAGERESOURCES_TABLE ADDR(0x52629D) + 1 // mov eax, offset table
#define LOADLANGUAGERESOURCES_TABLEEND ADDR(0x5262AC) + 1 // cmp eax, offset end
#define LOADLANGUAGERESOURCES_TABLEINDEX ADDR(0x526309) + 3 // lea esi, table[esi*4]
#define SETCURRENTLANGUAGE_TABLE ADDR(0x532E84) + 1
#define SETCURRENTLANGUAGE_TABLEEND ADDR(0x532E9E) + 1
#define SETCURRENTLANGUAGE_TABLEINDEX ADDR(0x532FC3) + 3

// --- Language at boot
#define LOADGLOBALCHUNKS_LOADCURRENTLANGUAGE ADDR(0x652260) // LoadCurrentLanguage (0x533010): SetCurrentLanguage(language from the registry)
inline int(*GetOSLanguage)() = (int(*)())ADDR(0x6DEB40); // From the registry value Language, in the game's list at 0x9D9688. 0 if there is none
inline const char*(*GetRegistryKeyName)() = (const char*(*)())ADDR(0x6DEDB0); // Under HKEY_LOCAL_MACHINE
void LoadCurrentLanguage_Hook();

// --- Other files and fixes for the new languages
#define INITLOCALIZATION_STRINGPOOLSIZE ADDR(0x526151) + 2 // add esi, 37FC8h: room for the language files in the language memory pool
#define LANGUAGE_STRINGPOOLSIZE 0x37FC8
#define CREDITS_GETCURRENTLANGUAGE1 ADDR(0x5AAFA8) // FeCreditsScreen::LoadCreditsFile: CREDITS\<Language>.TXT, NA_ or UK_ first for English
#define CREDITS_GETCURRENTLANGUAGE2 ADDR(0x5AAFBD)
#define CREDITS_GETLANGUAGENAME ADDR(0x5AAFAE)
int __cdecl Credits_GetCurrentLanguage_Hook();

// --- Formats
#define SETCURRENTLANGUAGE_SETLOCALEINFO ADDR(0x532F9B) // bPrintfSetLocaleInfo (0x455900), after the language files are loaded
#define SETCURRENTLANGUAGE_SPEEDUNITS ADDR(0x532FA3) + 2 // cmp _CurrentLanguage, edi (0): MPH for English, KM/H for the others
#define SHOULDSHOWSUBTITLES_LANGUAGE ADDR(0x52B902) + 2 // cmp _CurrentLanguage, eax (0): not in English
#define TIMEFORMAT_GETCURRENTLANGUAGE ADDR(0x6464F9) // Time formatter (0x6464E0), English uses the default templates
#define TIMEFORMAT_LONG ADDR(0x64654B) + 1 // mov eax, offset "00:00:00"
#define TIMEFORMAT_LONG_EMPTY ADDR(0x646552) + 1 // "--:--:--"
#define TIMEFORMAT_SHORT ADDR(0x64667F) + 1 // mov esi, offset "0:00.00"
#define TIMEFORMAT_SHORT_EMPTY ADDR(0x646686) + 1 // "-:--.--"
inline injector::hook_back<char(__cdecl*)(char Decimal, char Thousands, char Grouping)> hb_bPrintfSetLocaleInfo;
char __cdecl bPrintfSetLocaleInfo_Hook(char Decimal, char Thousands, char Grouping);
int __cdecl SpeedUnits_GetCurrentLanguage_Hook();
int __cdecl TimeFormat_GetCurrentLanguage_Hook();

// --- Movie subtitles
#define SUBTITLE_FOLDER "SUBTITLES"
#define SUBTITLE_EXTENSION ".sub"
#define SUBTITLE_END 0xFFFF
#define BCHUNK_LANGUAGE_HISTOGRAM 0x39001
struct SubtitleKeyFrame // SUBTITLES\<Movie>.sub (SubTitler::Load, 0x5531A0)
{
	WORD Time; // Tenths of a second
	WORD Unused;
	Hash StringHash;
};
static_assert(sizeof(SubtitleKeyFrame) == 8);

#define _LanguageHistogram ADDR(0xA0B3B0) // WORD*: packed strings' characters from 0x80 to Unicode (bChunk 0x39001)

struct LanguageFormat
{
	LanguageNumberFormat Number; // LanguageInfo::NumberFormat points to it
	char HourSeparator;
	char MinuteSeparator;
	char SecondSeparator;
	int MetricUnits; // Default speed units: 0 = MPH, 1 = KM/H
	int Subtitles;
	bool ShowInLanguageSelect;
	std::string Name; // In the language select screen, UTF-8. Empty = the language file's LANG_<Language>_NO_TRANSLATION
	std::string LicenseAgreement; // File in LANGUAGES
	std::string Textures; // Streaming texture pack in LANGUAGES
	std::string MovieLanguage; // MOVIES\\<Movie>_<MovieLanguage>_<MovieRegion>.vp6. Empty = the language's name
	std::string MovieRegion; // Empty = the game's, pal in Europe and ntsc elsewhere
};
struct Language
{
	LanguageInfo Info;
	LanguageFormat Format;
	std::string Name; // Of the files, like CHINESE_TRAD
	std::string Files[3]; // Global, FrontEnd, InGame
	bool IsDefault = false; // In the game's table
	bool HasFiles = false;
	std::string PackedName; // Format.Name for the game
};
inline void(__cdecl* SetCurrentLanguage)(int Language) = (void(__cdecl*)(int))ADDR(0x532E60);
const char* __cdecl Credits_GetLanguageName_Hook(int Language);

// --- Language textures (fonts): the game streams eight names for each of global, front end and in-game from LANGUAGES\LanguageTextures.bin.
// A language can have a pack of its own in place of it. It's loaded with the language, and the default one stays for what it doesn't have.
// Both can have font chunks (bChunk 0x30201, the glyphs) after the texture pack, the game doesn't read them. They win over the game's fonts.
struct bChunk
{
	DWORD ID;
	DWORD Size;
};
#define LANGUAGETEXTURES_LOAD_MAX 64 // At once, the game counts the pending ones in a byte
#define BCHUNK_FENGFONT 0x30201
#define FENGFONTCHUNK_DATA (256 + 256) // After the font's and its texture's names
#define CHUNKLOADER_FENGFONT ADDR(0x9D5F38) // bChunkLoader table: font loader, 0x53BA80
#define CHUNKUNLOADER_FENGFONT ADDR(0x9D5F98) // and unloader, 0x543300
#define INITLOCALIZATION_WAITFORTEXTURES ADDR(0x5261B7)
inline int(__cdecl* hb_LoaderFEngFont)(void* Chunk) = nullptr; // Adds the font to the front of the list, the first one with a name is used
inline int(__cdecl* hb_UnloaderFEngFont)(void* Chunk) = nullptr; // Unloads the first font with the chunk's name
int __cdecl LoaderFEngFont_Hook(void* Chunk);
int __cdecl UnloaderFEngFont_Hook(void* Chunk);
void __cdecl InitLocalization_WaitForTextures_Hook(const char* FileName);
#define LANGUAGETEXTURES_DEFAULT "LANGUAGES\\LANGUAGETEXTURES.BIN"
#define LANGUAGETEXTURES_DEFAULT_NAME "LanguageTextures.bin"
#define SETCURRENTLANGUAGE_LOADRESOURCES ADDR(0x532F63) // LoadLanguageResources, after the old language's are unloaded
#define LOADLANGUAGERESOURCES_WAITFORTEXTURES ADDR(0x5264BE)
#define CLOSELOCALIZATION_UNLOADTEXTURES ADDR(0x5261C5)
inline const GameAddress LanguageTextures_Load_Calls[] = { 0x52643C, 0x526475, 0x5264A2 }; // LoadLanguageResources
inline const GameAddress LanguageTextures_Unload_Calls[] = { 0x526338, 0x52635A, 0x52637C, 0x532EF6, 0x532F12, 0x532F2E }; // LoadLanguageResources, SetCurrentLanguage

inline int(__cdecl* eLoadStreamingTexturePack)(const char* FileName, void(__cdecl* Callback)(void*), void* Param, int Pool) = (int(__cdecl*)(const char*, void(__cdecl*)(void*), void*, int))ADDR(0x517690);
inline int(__cdecl* eUnloadStreamingTexturePack)(const char* FileName) = (int(__cdecl*)(const char*))ADDR(0x5176C0);
inline injector::hook_back<void(__cdecl*)(char Global, char FrontEnd, char InGame, char Wait)> hb_SetCurrentLanguage_LoadLanguageResources;
inline injector::hook_back<void(__cdecl*)(unsigned int* Hashes, int NumHashes, void(__cdecl* Callback)(void*), void* Param, int Pool, int OverflowPool)> hb_LanguageTextures_Load;
inline injector::hook_back<int(__cdecl*)(unsigned int* Hashes, int NumHashes)> hb_LanguageTextures_Unload;
inline injector::hook_back<void(__cdecl*)(const char* FileName)> hb_LanguageTextures_Wait; // eWaitForStreamingTexturePackLoading
inline injector::hook_back<int(__cdecl*)(const char* FileName)> hb_LanguageTextures_UnloadPack; // eUnloadStreamingTexturePack
void __cdecl SetCurrentLanguage_LoadLanguageResources_Hook(char Global, char FrontEnd, char InGame, char Wait);
void __cdecl LanguageTextures_Load_Hook(unsigned int* Hashes, int NumHashes, void(__cdecl* Callback)(void*), void* Param, int Pool, int OverflowPool);
int __cdecl LanguageTextures_Unload_Hook(unsigned int* Hashes, int NumHashes);
void __cdecl LanguageTextures_Wait_Hook(const char* FileName);
int __cdecl LanguageTextures_UnloadPack_Hook(const char* FileName);
void* GetLanguageTextureInfo(Hash TextureHash, bool Default); // From the language's own pack or the default one, nullptr if it isn't loaded there
void* GetLanguageFontTextureInfo(Hash TextureHash); // From the default one, if it also has the font that uses it

const char* GetLanguageDisplayName(int Language); // Like in the language select screen, in the current language's characters
// The choice in the select screen or the option is saved with the video settings, and the game starts in it
#define BOOTFLOW_SELECT_SETCURRENTLANGUAGE ADDR(0x53347E) // FEBootFlowStateManager::HandleOptionSelected
void __cdecl SetAndSaveLanguage(int Language);
void SavedLanguage_Install(); // After Languages_Install

int GetNextLanguage(int Language, int Amount); // Of the ones in the language select screen

void Languages_Install(); // Before LanguageSelect_Install, which uses the new table
bool IsLanguageAvailable(int Language); // For the language select screen
const char* GetEnglishSubtitle(Hash StringHash); // nullptr if it isn't a text of SUBTITLES\*.sub
std::wstring GetLicenseAgreement(); // The current language's, English's if it doesn't exist. Empty if there is none
void GetMovieSuffixes(std::string& MovieLanguage, std::string& MovieRegion); // The current language's, only changes the ones it has
const char* GetMemcardLanguageName(int Language); // For memcard/LOCALE_%s.loc, English's if it doesn't exist
std::string GetExtraLanguageFileName(const char* Language, const char* Suffix); // LANGUAGES\<Language><Suffix>, English's if it doesn't exist

Language* FindLanguage(int ID);

std::vector<int> GetAvailableLanguages(); // In the order of the select screen
