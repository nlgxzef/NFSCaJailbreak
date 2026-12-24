#include "stdafx.h"
#include "MoviePlayer.h"
#include "Languages.h"
#include "ScreenPrintf.h"
#include "DebugLog.h"
#include "Settings.h"
#include "GlobalVariables.h"
#include "WidescreenHUD.h"
#include "Interfaces.h"
#include "GRaceStatus.h"
#include "Attrib.h"
#include "CameraMover.h"

// 0x8B82F0 (MoviePlayer renderable operations vtable: release the video data buffers)
// GVR's version frees the buffers through the default allocator (aligned_free) instead of the one that allocated them, which crashes when a movie ends.
// Free them through the renderable operations' own allocator like PC (sub_55D540).
int __fastcall MovieRenderableOperations_ReleaseBuffers(DWORD* RenderableOperations, void*, DWORD* Renderable)
{
	DWORD* Allocator = (DWORD*)RenderableOperations[1];
	for (DWORD i = 0; i < Renderable[14]; i++)
	{
		DWORD Buffer[4] = { Renderable[1 + i], 0, 0, 0 };
		((void(__thiscall*)(DWORD*, DWORD*))(*(DWORD**)Allocator)[2])(Allocator, Buffer);
		Renderable[1 + i] = 0;
		Renderable[4 + i] = 0;
	}
	Renderable[10] = 0;
	Renderable[11] = 0;
	Renderable[12] = 4;
	return 0;
}

// 0x52E9C3 (GetMovieFileName): the suffixes of LANGUAGES\<Language>.ini (LanguageFormats), and the English movie when the language has none
// ([Resources] FallbackToEnglishMovies: NTSC then PAL, or PAL then NTSC). Language and Region are the game's, starting with _
int __cdecl GetMovieFileName_SNPrintf_Hook(char* Buffer, int Size, const char* /*Format*/, const char* /*Folder*/, const char* /*Prefix*/, const char* Movie, const char* Language, const char* Region, const char* Extension)
{
	std::string MovieLanguage = Language + 1;
	std::string MovieRegion = Region + 1;
	if (LanguageFormats) GetMovieSuffixes(MovieLanguage, MovieRegion);

	int Length = _snprintf_s(Buffer, Size, _TRUNCATE, "MOVIES\\%s_%s_%s%s", Movie, MovieLanguage.c_str(), MovieRegion.c_str(), Extension);
	if (Length < 0 || bFileExists(Buffer) || FallbackToEnglishMovies == FALLBACKMOVIES_OFF) return Length;

	std::string Wanted = Buffer;
	const char* Regions[2] = { "ntsc", "pal" };
	if (FallbackToEnglishMovies == FALLBACKMOVIES_PAL) std::swap(Regions[0], Regions[1]);
	for (const char* FallbackRegion : Regions)
	{
		Length = _snprintf_s(Buffer, Size, _TRUNCATE, "MOVIES\\%s_english_%s%s", Movie, FallbackRegion, Extension);
		if (Length >= 0 && bFileExists(Buffer))
		{
			DebugLog("Movie %s not found, using english_%s", Wanted.c_str(), FallbackRegion);
			return Length;
		}
	}

	DebugLog("Movie %s not found, no English one either", Wanted.c_str());
	return _snprintf_s(Buffer, Size, _TRUNCATE, "%s", Wanted.c_str());
}

// 0x562B00 (call MoviePlayer::Play): PS3 prints the movie's name when it starts
int __fastcall MoviePlayer_Play_Hook(void* MoviePlayer, void*)
{
	if (DoScreenPrintf && ScreenPrintfMovies) ScreenPrintf(-300, -80, 5.0f, "FMV: [%s]", (const char*)MoviePlayer + MOVIEPLAYER_FILENAME);
	return hb_MoviePlayer_Play.fun(MoviePlayer);
}
