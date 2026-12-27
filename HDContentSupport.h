#pragma once

#include "ResourceFiles.h"
#include "ScreenPrintf.h"
#include "FEngFont.h"
#include <stdint.h>
#include "includes\injector\injector.hpp"

// Aero_'s NFSC HD Content Support (https://github.com/AeroWidescreen/NFSHDContentSupport), built in with permission.
// Bigger font and cursor textures draw at the original size.

// The game uses the font texture's size in two places: glyph positions in it (FEngFont::PrintCharacter), and half a texel taken
// off the edges (DrawFEPoly). Both need the size that the font's glyphs were made for.
// The mod has a list of PC's fonts with their sizes. Here it comes from the glyphs, so it works with any font, like GVR's own:
// FONT_IMPACTHUD, SOFACHROME (both 512x512) and ARIALBLACK (512x256).

// GameMalloc(sizeof(FEngFont)) in LoaderFEngFont (0x53BA80), with the fields below added to it
struct FEngFontHD : FEngFont
{
	short GlyphsWidth; // Smallest texture that the glyphs fit in, powers of 2
	short GlyphsHeight;
	bool GameGlyphs; // The glyphs are the game's (GameFontGlyphs), so the size above is the original texture's
};

#define LOADERFENGFONT_SIZE (ADDR(0x53BAA2) + 1) // BYTE
#define LOADERFENGFONT_CONSTRUCT ADDR(0x53BABF) // Only call to the constructor, 0x530430

#define RENDERSTRING_PRINTCHARACTER ADDR(0x5436DD) // FEngFont::RenderString, only call to 0x530610

#define DRAWFEPOLYNOMASK_DRAWFEPOLY ADDR(0x6C525F)
#define DRAWFEPOLYMASKED_DRAWFEPOLY ADDR(0x6D235A)
inline injector::hook_back<int(__cdecl*)(float* Poly, void* Texture, int Flags)> hb_DrawFEPoly_Font;
inline injector::hook_back<int(__cdecl*)(float* Poly, void* Texture, int Flags)> hb_DrawFEPoly_FontMasked;
int __cdecl DrawFEPoly_Font_Hook(float* Poly, void* Texture, int Flags);
int __cdecl DrawFEPoly_FontMasked_Hook(float* Poly, void* Texture, int Flags);

// FEDrawMouseCursor (0x52FC60): the cursor is drawn as big as its texture (PC_CURSOR, 16x16)
#define HDCONTENT_CURSOR_SIZE 16
#define FEDRAWMOUSECURSOR_WIDTH1 ADDR(0x52FD77) // movsx eax, [esi+28h] (TextureInfo::Width)
#define FEDRAWMOUSECURSOR_WIDTH2 ADDR(0x52FD8D) // movsx ecx, [esi+28h]
#define FEDRAWMOUSECURSOR_HEIGHT1 ADDR(0x52FDA4) // movsx edx, [esi+2Ah] (TextureInfo::Height)
#define FEDRAWMOUSECURSOR_HEIGHT2 ADDR(0x52FDBF) // movsx eax, [esi+2Ah]

void HDContentSupport_Install(); // After the FE layout's DrawFEPoly hooks

// The font texture has its original size while this exists
struct FontTextureSize
{
	TextureInfo* Texture = nullptr;
	short Width = 0;
	short Height = 0;

	FontTextureSize(FEngFont* Font)
	{
		TextureInfo* T = Font ? Font->Texture : nullptr;
		if (!T || T->Width <= 0 || T->Height <= 0) return;

		FEngFontHD* HD = (FEngFontHD*)Font;
		if (HD->GlyphsWidth <= 0 || HD->GlyphsHeight <= 0) return;

		short OriginalWidth = HD->GlyphsWidth;
		short OriginalHeight = HD->GlyphsHeight;
		if (!HD->GameGlyphs)
		{
			// So the smaller scale is used for both directions, it's 1 if the glyphs were made for this texture.
			float Scale = min((float)T->Width / OriginalWidth, (float)T->Height / OriginalHeight);
			OriginalWidth = (short)(T->Width / Scale + 0.5f);
			OriginalHeight = (short)(T->Height / Scale + 0.5f);
		}
		if (T->Width == OriginalWidth && T->Height == OriginalHeight) return;

		Texture = T;
		Width = T->Width;
		Height = T->Height;
		T->Width = OriginalWidth;
		T->Height = OriginalHeight;
	}

	~FontTextureSize()
	{
		if (!Texture) return;
		Texture->Width = Width;
		Texture->Height = Height;
	}

	FontTextureSize(const FontTextureSize&) = delete;
	FontTextureSize& operator=(const FontTextureSize&) = delete;
};
