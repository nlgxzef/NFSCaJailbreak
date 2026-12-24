#include "stdafx.h"
#include "stdio.h"
#include "HDContentSupport.h"
#include "Settings.h"
#include <algorithm>



static FEngFont* FindFontWithTexture(void* Texture)
{
	if (!Texture) return nullptr;

	FEngFont* Head = (FEngFont*)_FEngFonts;
	for (FEngFont* Font = Head->Next; Font && Font != Head; Font = Font->Next)
	{
		if (Font->Texture == Texture) return Font;
	}
	return nullptr;
}

// 0x6C525F, 0x6D235A (FE polygons without and with a mask), call to 0x6CD720 (draw FE polygon) or to the FE layout's hook
int __cdecl DrawFEPoly_Font_Hook(float* Poly, void* Texture, int Flags)
{
	FontTextureSize Size(FindFontWithTexture(Texture));
	return hb_DrawFEPoly_Font.fun(Poly, Texture, Flags);
}

int __cdecl DrawFEPoly_FontMasked_Hook(float* Poly, void* Texture, int Flags)
{
	FontTextureSize Size(FindFontWithTexture(Texture));
	return hb_DrawFEPoly_FontMasked.fun(Poly, Texture, Flags);
}

// movsx Register, word ptr [esi+x] -> push Size, pop Register, nop
static void WriteCursorSize(uintptr_t Address, BYTE PopRegister)
{
	injector::WriteMemory<BYTE>(Address, 0x6A, true);
	injector::WriteMemory<BYTE>(Address + 1, HDCONTENT_CURSOR_SIZE, true);
	injector::WriteMemory<BYTE>(Address + 2, PopRegister, true);
	injector::WriteMemory<BYTE>(Address + 3, 0x90, true);
}

void HDContentSupport_Install()
{
	if (HDFontSupport)
	{
		injector::WriteMemory<BYTE>(LOADERFENGFONT_SIZE, sizeof(FEngFontHD), true);
		hb_FEngFont_Construct.fun = injector::MakeCALL(LOADERFENGFONT_CONSTRUCT, FEngFont_Construct_Hook, true).get();
		hb_FEngFont_PrintCharacter.fun = injector::MakeCALL(RENDERSTRING_PRINTCHARACTER, FEngFont_PrintCharacter_Hook, true).get();
		hb_DrawFEPoly_Font.fun = injector::MakeCALL(DRAWFEPOLYNOMASK_DRAWFEPOLY, DrawFEPoly_Font_Hook, true).get();
		hb_DrawFEPoly_FontMasked.fun = injector::MakeCALL(DRAWFEPOLYMASKED_DRAWFEPOLY, DrawFEPoly_FontMasked_Hook, true).get();
	}

	if (HDCursorSupport)
	{
		WriteCursorSize(FEDRAWMOUSECURSOR_WIDTH1, 0x58); // eax
		WriteCursorSize(FEDRAWMOUSECURSOR_WIDTH2, 0x59); // ecx
		WriteCursorSize(FEDRAWMOUSECURSOR_HEIGHT1, 0x5A); // edx
		WriteCursorSize(FEDRAWMOUSECURSOR_HEIGHT2, 0x58); // eax
	}
}
