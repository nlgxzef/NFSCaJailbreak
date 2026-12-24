#include "stdafx.h"
#pragma comment(lib, "version.lib")
#include "FESplashScreen.h"
#include "FEObject.h"
#include "CustomStrings.h"
#include "GlobalVariables.h"
#include "PCFNGs.h"
#include "Settings.h"
#include "BuildRegion.h"

// "1.0.0.400" from the ASI's version resource
void GetJailbreakVersionString(char* Buffer, size_t Size)
{
	int Parts[4] = { 0, 0, 0, 0 };

	HMODULE Module = NULL;
	char Path[MAX_PATH];
	GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)&GetJailbreakVersionString, &Module);
	if (Module && GetModuleFileNameA(Module, Path, MAX_PATH))
	{
		DWORD Handle = 0;
		DWORD InfoSize = GetFileVersionInfoSizeA(Path, &Handle);
		if (InfoSize)
		{
			std::vector<BYTE> Info(InfoSize);
			VS_FIXEDFILEINFO* FileInfo = NULL;
			UINT Length = 0;
			if (GetFileVersionInfoA(Path, 0, InfoSize, Info.data()) && VerQueryValueA(Info.data(), "\\", (void**)&FileInfo, &Length) && FileInfo)
			{
				Parts[0] = HIWORD(FileInfo->dwFileVersionMS);
				Parts[1] = LOWORD(FileInfo->dwFileVersionMS);
				Parts[2] = HIWORD(FileInfo->dwFileVersionLS);
				Parts[3] = LOWORD(FileInfo->dwFileVersionLS);
			}
		}
	}

	sprintf_s(Buffer, Size, "%d.%d.%d.%d", Parts[0], Parts[1], Parts[2], Parts[3]);
}

// 0x5B8337 (FESplashScreen::FESplashScreen, FEngPrintf of GVR's version "1.3")
// Show the game version and the NFSCa Jailbreak version ("^" is a new line), and add the credits after the copyright.
int __cdecl FESplashScreen_PrintVersion_Hook(const char* PackageName, Hash Object, const char*, const char* GameVersion)
{
	FEPackage* Package = (FEPackage*)FEngFindPackage(PackageName);
	FEString* Copyright = Package ? FindFEStringByLabel(Package->Objects, STRING_COPYRIGHT) : NULL;
	if (Copyright)
	{
		char Text[512];
		sprintf_s(Text, "%s^%s", GetLocalizedString(STRING_COPYRIGHT), GetCustomString("NFSCAJB_CREDITS"));
		SetFEStringBufferLength(Copyright, (int)strlen(Text) + 1);
		FEPrintfObject(Copyright, "%s", Text);
	}

	char Version[32], Text[256];
	GetJailbreakVersionString(Version, sizeof(Version));
	sprintf_s(Text, GetCustomString("NFSCAJB_VERSION"), GameVersion, Version); // The exe's version, then the ASI's
	SetFEStringBufferLength((FEString*)FEngFindObject(PackageName, Object), (int)strlen(Text) + 1);
	return FEngPrintf(PackageName, Object, "%s", Text);
}

// 0x5AB6D0 (PC 0x84A590): the LOGO image starts in its HIDE script (alpha 0) and only the IS_LOADED message plays its APPEAR script. GVR doesn't send it.
void __cdecl FESplashScreen_TextureLoaded(FESplashScreen* Screen)
{
	hb_FESplashScreen_TextureLoaded.fun(Screen);
	if (Screen) FEngQueuePackageMessage(*(void**)_FEngManager, FEHashUpper("IS_LOADED"), Screen->PackageFilename, 0);
}

// 0x5B8257: HD_GROUP ("EA HD, HD Compatible for optimal gaming"). PC and GVR always hide it, PS3 shows it on HD screens.
void __cdecl FESplashScreen_SetHDGroupVisibility_Hook(FEObject* Object, bool)
{
	FEObject_SetVisibility(Object, *(int*)_BackBufferHeight >= HD_SCREEN_HEIGHT);
}

// 0x5B82F6: PC and GVR say "CLICK to continue" (MENU_SPLASH_START_PROMPT_PC), PS3 "Press START button".
// PC and PS3 also show the ESRB notice about online play in the American version after this
void __cdecl FESplashScreen_SetStartPrompt_Hook(const char* PackageName, Hash Object, Hash LanguageHash)
{
	hb_FESplashScreen_SetStartPrompt.fun(PackageName, Object, SplashScreenStartPrompt ? FEHashUpper("MENU_SPLASH_START_PROMPT") : LanguageHash);
	if (!PCSplashScreen || !BuildRegion_IsAmerica()) return;
	FEObject* Notice = (FEObject*)FEngFindObject(PackageName, FEHashUpper("ONLINE_ESRB"));
	if (Notice) FEObject_SetScript(Notice, FEHashUpper("SHOW"), true);
}
