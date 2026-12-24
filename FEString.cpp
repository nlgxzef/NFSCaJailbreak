#include "stdafx.h"
#include "CustomStrings.h"
#include "ArcadeCareer.h"
#include "DebugLog.h"
#include "ResourceFiles.h"
#include "ScreenPrintf.h"
#include "Settings.h"
#include "GlobalVariables.h"
#include "WidescreenHUD.h"
#include "Interfaces.h"
#include "GRaceStatus.h"
#include "Attrib.h"
#include "CameraMover.h"
#include "FEObject.h"
#include "FEString.h"
#include "FEngFont.h"

// 0x53B26A, 0x53B2A5 (FEString label text: the label's string, else the FNG's text replaced by "UNLOCALIZED")
// UI_DebugCarCustomize.fng's title label (QUICK_RACE_CAR_SELECT) is in no language file. Keep the FNG's text, "Debug Car Customize", for it.
static Hash LastLabelHash;

bool FEString_GetLabelString_Hook(wchar_t* Buffer, int BufferSize, Hash StringHash)
{
	LastLabelHash = StringHash;
	return hb_FEString_GetLabelString.fun(Buffer, BufferSize, StringHash);
}

bool FEString_GetUnlocalizedString_Hook(wchar_t* Buffer, int BufferSize, Hash StringHash)
{
	if (LastLabelHash == STRING_QUICK_RACE_CAR_SELECT) return true;
	return hb_FEString_GetUnlocalizedString.fun(Buffer, BufferSize, StringHash);
}

// 0x558C49 (cFEngRender::RenderObject, FEString render): the crash in a safehouse jump.
// A string's render object keeps the font texture it was first made with, and rebuilding the string reuses it as it is.
// Other packages are unloaded with their render objects, but ScreenPrintf.fng stays, while going back to the front end
// loads the language's font textures again: the old TextureInfo is freed and the string drew with it. So each ScreenPrintf
// string gets its font's texture now. A font whose texture isn't loaded isn't drawn either (temporary diagnostics: each bad
// font is written to the debug log once).
void __stdcall FEString_Render_Hook(FEString* String, void* Cached)
{
	bool Ours = false;
	for (auto& Item : ScreenPrintItemTable)
	{
		if (Item.pFEString == String) { Ours = true; break; }
	}

	if (Ours)
	{
		FEngFont* Font = FEngFont_Find(String->Handle);
		if (Font)
		{
			unsigned int TextureHash = Font->TextureNameHash;
			TextureInfo* Texture = Font->Texture;
			bool Readable = Texture && !IsBadReadPtr(Texture, 0x60) && !IsBadReadPtr(Texture->PlatInfo, sizeof(TextureInfoPlatInfo)); // DrawFEPoly reads pD3DTexture
			if (Texture && (!Readable || Texture->NameHash != TextureHash))
			{
				static FEngFont* LoggedFont;
				static TextureInfo* LoggedTexture;
				if (LoggedFont != Font || LoggedTexture != Texture)
				{
					LoggedFont = Font;
					LoggedTexture = Texture;
					DebugLog("ScreenPrintf: font %08X (hash %08X) texture %08X has TextureInfo %08X (%s, hash %08X, [0] %08X), loaded TextureInfo %08X, game flow state %d",
						(DWORD)Font, Font->FontHash, TextureHash, (DWORD)Texture, Readable ? "readable" : "unreadable",
						Readable ? Texture->NameHash : 0, Readable ? (DWORD)Texture->PlatInfo : 0,
						(DWORD)GetTextureInfo(TextureHash, 0, 0), *(int*)_GameFlowManagerState);
				}
				return;
			}
			if (Cached && Texture) *(TextureInfo**)((BYTE*)Cached + FERENDEROBJECT_TEXTURE_INFO) = Texture;
		}
	}

	hb_FEString_Render.fun(String, Cached);
}
