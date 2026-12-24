#include "stdafx.h"
#include "HDContentSupport.h"
#include "Settings.h"
#include "Languages.h"
#include "ScreenPrintf.h"
#include "FEngFont.h"

// The fonts in PC's and GVR's files. Their glyphs fill their textures (more than half in both directions), so any texture size can be
// used with them, also with a different scale for the width and the height.
static const struct
{
	unsigned short NumGlyphs;
	short Right; // Where the glyphs end in the texture
	short Bottom;
} GameFontGlyphs[] =
{
	{ 223, 254, 159 }, // FONT_NFS_BODY, 256x256
	{ 192, 254, 157 }, // FONT_NFS_DEBUG, 256x256
	{ 259, 255, 214 }, // FONT_NFS_DEBUG, Russian
	{ 129, 510, 140 }, // FONT_NFS_TITLE, 512x256
	{ 257, 508, 225 }, // FONT_NFS_TITLE, Russian
	{ 41, 511, 286 }, // FONT_NFS_MOVIE_LARGE, 512x512
	{ 13, 126, 46 }, // TAC_NUMBERS, 128x64
	{ 95, 125, 92 }, // FONT_ICE, 128x128
	{ 95, 505, 506 }, // FONT_IMPACTHUD (GVR), 512x512
	{ 88, 498, 291 }, // SOFACHROME (GVR), 512x512
	{ 98, 504, 193 }, // ARIALBLACK (GVR), 512x256
};

static short GetTextureSizeFor(int Size)
{
	int Result = 1;
	while (Result < Size && Result < 0x4000) Result *= 2;
	return (short)Result;
}

// 0x5303E0 (FindFont): the game's lookup and replacement table, then [FontReplacements]
FEngFont* __cdecl FEngFont_Find_Hook(unsigned int FontHash)
{
	for (int Step = 0; Step < 8; Step++) // A replacement can be replaced again, without going round forever
	{
		FEngFont* Head = (FEngFont*)_FEngFonts;
		for (FEngFont* Font = Head->Next; Font != Head; Font = Font->Next)
			if (Font->FontHash == FontHash) return Font;

		unsigned int Replacement = 0;
		for (Hash* Pair = (Hash*)FENGFONT_REPLACEMENTTABLE; Pair < (Hash*)FENGFONT_REPLACEMENTTABLE_END; Pair += 2)
			if (Pair[0] == FontHash) Replacement = Pair[1];
		if (!Replacement)
			for (auto& Pair : FontReplacements)
				if (Pair.first == FontHash) Replacement = Pair.second;
		if (!Replacement) return nullptr;
		FontHash = Replacement;
	}
	return nullptr;
}

void FEngFont_InstallReplacements()
{
	if (!FontReplacements.empty()) injector::MakeJMP(FENGFONT_FINDFONT, FEngFont_Find_Hook, true);
}

// 0x53BABF (LoaderFEngFont), call to 0x530430 (FEngFont constructor)
FEngFont* __fastcall FEngFont_Construct_Hook(FEngFont* Font, void*, void* Chunk)
{
	FEngFont* Result = hb_FEngFont_Construct.fun(Font, nullptr, Chunk);

	FEngFontHD* HD = (FEngFontHD*)Font;
	HD->GlyphsWidth = 0;
	HD->GlyphsHeight = 0;
	HD->GameGlyphs = false;

	RealFontOldFont* Data = Font->Font;
	if (Data && Data->NumGlyphs > 0)
	{
		int Right = 0, Bottom = 0;
		int GlyphSize = (Data->Flags & REALFONT_LARGE_GLYPHS) ? sizeof(RealFontOldGlyph) : REALFONT_SMALL_GLYPH_SIZE;
		BYTE* Glyphs = (BYTE*)Data + Data->GlyphTable;

		for (int i = 0; i < Data->NumGlyphs; i++)
		{
			RealFontOldGlyph* Glyph = (RealFontOldGlyph*)(Glyphs + i * GlyphSize);
			Right = max(Right, Glyph->U + Glyph->Width);
			Bottom = max(Bottom, Glyph->V + Glyph->Height);
		}

		if (Right > 0 && Bottom > 0)
		{
			HD->GlyphsWidth = GetTextureSizeFor(Right);
			HD->GlyphsHeight = GetTextureSizeFor(Bottom);
			for (auto& Game : GameFontGlyphs)
			{
				if (Data->NumGlyphs == Game.NumGlyphs && Right == Game.Right && Bottom == Game.Bottom) HD->GameGlyphs = true;
			}
		}
	}

	return Result;
}

// 0x5436DD (FEngFont::RenderString), call to 0x530610 (FEngFont::PrintCharacter)
void* __fastcall FEngFont_PrintCharacter_Hook(FEngFont* Font, void*, RealFontOldGlyph* Glyph, float X, float Y, unsigned int* Colors, void* RenderObject)
{
	FontTextureSize Size(Font);
	return hb_FEngFont_PrintCharacter.fun(Font, nullptr, Glyph, X, Y, Colors, RenderObject);
}
