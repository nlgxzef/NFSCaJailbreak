#include "stdafx.h"
#include "CustomStrings.h"
#include "ArcadeCareer.h"
#include "DebugLog.h"
#include "ResourceFiles.h"
#include <set>

CustomString CustomStrings[] =
{
	// Video options (OPTION_VIDEO_ like ProStreet; OPTION_VIDEO_SCREEN_X/Y are ProStreet's own keys)
	{ "OPTION_VIDEO_SCREEN_SCALE", "Screen Scale" },
	{ "OPTION_VIDEO_SCREEN_X", "Screen Position X" },
	{ "OPTION_VIDEO_SCREEN_Y", "Screen Position Y" },
	{ "OPTION_VIDEO_WINDOW_MODE", "Window Mode" },
	{ "OPTION_VIDEO_FULLSCREEN", "Fullscreen" },
	{ "OPTION_VIDEO_BORDERLESS", "Borderless" },
	{ "OPTION_VIDEO_BORDER", "Border" },
	{ "OPTION_VIDEO_RESIZABLE_BORDER", "Resizable Border" },
	{ "OPTION_VIDEO_BORDERLESS_FULLSCREEN", "Borderless Fullscreen" },
	{ "OPTION_VIDEO_BORDERLESS_FULLSCREEN_STRETCHED", "Borderless Fullscreen Stretched" },
	{ "OPTION_VIDEO_DESKTOP_RESOLUTION", "Desktop (%d x %d)" },
	{ "OPTION_VIDEO_CUSTOM_RESOLUTION", "Custom (%d x %d)" },

	// Audio options ([Audio] PCRaceMusic = 2)
	{ "OPTION_AUDIO_COMPOSED_MUSIC", "Composed Music" },

	// Splash screen
	{ "NFSCAJB_CREDITS", "NFSCa Jailbreak - \xA9 2027 nlgxzef & NFS Unlimiter community. No rights reserved." },
	{ "NFSCAJB_VERSION", "Game %s^NFSCaJB v%s" }, // The exe's version, then the ASI's

	// Arcade Career (event names come from GvrTuning\CarbonCareer.txt, see ArcadeCareer.cpp)
	{ "GVR_ARCADE_CAREER", "ARCADE CAREER" },
	{ "GVR_AC_YEAR_1", "YEAR 1" },
	{ "GVR_AC_YEAR_2", "YEAR 2" },
	{ "GVR_ARCADE_PRESETS", "ARCADE PRESETS" }, // Car select category
	{ "GVR_AC_AREA_MUSCLE", "MUSCLE" },
	{ "GVR_AC_AREA_IMPORT", "IMPORT" },
	{ "GVR_AC_AREA_EXOTIC", "EXOTIC" },
	{ "GVR_AC_AREA_EXTREME", "EXTREME" },
	{ "GVR_AC_GOAL_WIN", "RACE" },
	{ "GVR_AC_GOAL_BOSS", "BOSS RACE" },
	{ "GVR_AC_GOAL_TIME", "TIME ATTACK" },
	{ "GVR_AC_GOAL_POINTS", "POINTS" },
	{ "GVR_AC_DESC_WIN", "Come in 1st." },
	{ "GVR_AC_DESC_BOSS", "Beat the boss." },
	{ "GVR_AC_DESC_TIME", "Finish within %s seconds." },
	{ "GVR_AC_DESC_POINTS", "Score more than %s points." },
	{ "GVR_AC_LOCKED_STAGE", "Complete every event in the previous stage to unlock this event." },
	{ "GVR_AC_LOCKED_YEAR", "Complete Year 1 to unlock Year 2." },
	{ "GVR_AC_NOT_COMPLETED", "Not completed" },
	{ "GVR_AC_RANDOM_CAR", "Random %s Car" }, // %s = GVR_AC_AREA_*
};

// Fallback texts added at runtime
static std::map<Hash, std::string> RuntimeStrings;

static Hash GetKeyHash(CustomString& String)
{
	if (!String.KeyHash) String.KeyHash = bStringHash(String.Key);
	return String.KeyHash;
}

const char* GetCustomString(const char* Key)
{
	Hash KeyHash = GetCustomStringHash(Key);
	return KeyHash ? GetLocalizedString_Hook(KeyHash) : Key;
}

Hash GetCustomStringHash(const char* Key)
{
	for (auto& String : CustomStrings)
	{
		if (!strcmp(String.Key, Key)) return GetKeyHash(String);
	}
	return 0;
}

Hash AddCustomString(const char* Key, const char* String)
{
	Hash KeyHash = bStringHash(Key);
	RuntimeStrings[KeyHash] = String;
	return KeyHash;
}


// Same search as GetLocalizedString (0x5267B0) without its "string not found" fallback
const char* SearchLanguageFiles(Hash StringHash)
{
	if (const char* Jailbreak = SearchJailbreakLanguageFile(StringHash)) return Jailbreak;
	for (int i = 0; i < 3; i++)
	{
		void* Table = ((void**)_LanguageStringTables)[i];
		int Count = ((int*)_LanguageStringCounts)[i];
		if (!Table) continue;

		const char* Result = nullptr;
		__asm
		{
			push ebx
			push esi
			push edi
			mov edx, StringHash
			mov ecx, Count
			mov ebx, Table
			mov eax, _SearchStringTable
			call eax
			pop edi
			pop esi
			pop ebx
			mov Result, eax
		}
		if (Result) return Result;
	}
	return nullptr;
}

const char* __cdecl GetLocalizedString_Hook(Hash StringHash)
{
	StringHash = ArcadeCareer::SubstituteString(StringHash);

	const char* Fallback = nullptr;
	for (auto& String : CustomStrings)
	{
		if (GetKeyHash(String) == StringHash)
		{
			Fallback = String.String;
			break;
		}
	}
	if (!Fallback)
	{
		auto Runtime = RuntimeStrings.find(StringHash);
		if (Runtime != RuntimeStrings.end()) Fallback = Runtime->second.c_str();
	}

	if (Fallback)
	{
		const char* Language = SearchLanguageFiles(StringHash);
		return Language ? Language : Fallback;
	}

	// Diagnostic: log each hash no language file has, once (UNLOCALIZED on screen)
	if (!SearchLanguageFiles(StringHash))
	{
		static std::set<Hash> LoggedHashes;
		if (LoggedHashes.insert(StringHash).second) DebugLog("GetLocalizedString: no string for %08X (from %08X)", StringHash, (unsigned int)_ReturnAddress());
	}

	return hb_GetLocalizedString.fun(StringHash);
}
