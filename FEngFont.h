#pragma once

#include "ResourceFiles.h"
#include "ScreenPrintf.h"

struct FEngFont
{
	FEngFont* Next;
	FEngFont* Prev;
	void* TextureNext; // eTexture: its list node, the name hash and the TextureInfo
	void* TexturePrev;
	unsigned int TextureNameHash;
	TextureInfo* Texture;
	RealFontOldFont* Font;
	float ZValue;
	unsigned int FontHash;
	char* FontName;
	char* TextureName;
	float Height;
	float BaselineOffset;
	float LeadingScale;
};
static_assert(sizeof(FEngFont) == 0x38, "FEngFont");
static_assert(offsetof(FEngFont, FontHash) == 0x20, "FEngFont::FontHash");

inline FEngFont*(__cdecl* FEngFont_Find)(unsigned int FontHash) = (FEngFont*(__cdecl*)(unsigned int))ADDR(0x5303E0); // Aliases at 0x9D0B48

inline injector::hook_back<FEngFont*(__fastcall*)(FEngFont* Font, void*, void* Chunk)> hb_FEngFont_Construct;
FEngFont* __fastcall FEngFont_Construct_Hook(FEngFont* Font, void*, void* Chunk);

inline injector::hook_back<void*(__fastcall*)(FEngFont* Font, void*, RealFontOldGlyph* Glyph, float X, float Y, unsigned int* Colors, void* RenderObject)> hb_FEngFont_PrintCharacter;
void* __fastcall FEngFont_PrintCharacter_Hook(FEngFont* Font, void*, RealFontOldGlyph* Glyph, float X, float Y, unsigned int* Colors, void* RenderObject);

#define FENGFONT_CONSTRUCTOR_TABLE ADDR(0x5304B2) + 1 // Takes _<Language> off the font names
#define FENGFONT_CONSTRUCTOR_TABLEEND ADDR(0x5304C1) + 1
#define FENGFONT_CONSTRUCTOR_TABLEINDEX ADDR(0x530501) + 3
// --- Font replacements ([FontReplacements]) ---
// FindFont (0x5303E0, PC 0x585B30) finds a font by FEHashUpper of its name without _<Language>, the newest one first. When none is loaded
// it only has its own replacement table (0x9D0B48, one pair), then it returns null: the renderer skips the text and some callers crash
// (FEStringListBuilder::AddString, TutorialSubTitler, ShowExhaustWarning). Language mods made for PC don't have the arcade's fonts
// (ARIALBLACK, SOFACHROME, FONT_IMPACTHUD), so these are drawn with another loaded font instead.
#define FENGFONT_FINDFONT ADDR(0x5303E0)
#define FENGFONT_REPLACEMENTTABLE ADDR(0x9D0B48) // { Hash Font, Replacement }
#define FENGFONT_REPLACEMENTTABLE_END ADDR(0x9D0B50)
FEngFont* __cdecl FEngFont_Find_Hook(unsigned int FontHash);
void FEngFont_InstallReplacements();

#define FENGFONT_CONSTRUCTOR_NUMLANGUAGES ADDR(0x5304F1) + 2 // cmp ebp, eLANGUAGE_MAX (BYTE)
