#pragma once

#include "InGameFunctions.h"
#include "Defines.h"

// Strings the language files lack. Each has its own key (OPTION_VIDEO_ for video options, GVR_ for Arcade Career), so the language files can still provide (or translate) it:
// GetLocalizedString returns the language file's string if it has the key, the fallback text here otherwise.
struct CustomString
{
	const char* Key;
	const char* String;
	Hash KeyHash;
};

extern CustomString CustomStrings[];
const char* GetCustomString(const char* Key);
Hash GetCustomStringHash(const char* Key);
Hash AddCustomString(const char* Key, const char* String); // Fallback text read at runtime (from game files)
const char* SearchLanguageFiles(Hash StringHash); // nullptr if no loaded language file has it

enum : DWORD { _SearchStringTable = ADDR(0x526550) }; // const char* (edx = Hash, ecx = Count, ebx = Table)
#define _LanguageStringTables ADDR(0xA08AF8) // void*[3]
#define _LanguageStringCounts ADDR(0xA08B04) // int[3]

inline injector::hook_back<decltype(GetLocalizedString)> hb_GetLocalizedString;
const char* __cdecl GetLocalizedString_Hook(Hash StringHash);

#define STRING_UNLOCALIZED 0x136E857F // "UNLOCALIZED"
#define STRING_QUICK_RACE_CAR_SELECT 0xBB1779EA // Not in the language files, UI_DebugCarCustomize.fng's title label

// Wide string lookup, false if no language file has the key
inline bool(*GetLocalizedWideString)(wchar_t* Buffer, int BufferSize, Hash StringHash) = (bool(*)(wchar_t*, int, Hash))ADDR(0x533110);
