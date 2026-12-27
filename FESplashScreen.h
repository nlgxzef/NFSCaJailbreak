#pragma once

#include "InGameFunctions.h"
#include "FEObject.h"
#include "Defines.h"

#define WINDOW_TITLE "Need for Speed\x99" " Carbon Arcade" // Game window title (InitializeEverything)
void GetJailbreakVersionString(char* Buffer, size_t Size);
int __cdecl FESplashScreen_PrintVersion_Hook(const char* PackageName, Hash Object, const char*, const char* GameVersion);

// FESplashScreen (0x5B8170, DEMO_SPLASH.fng; PC 0x857630, PS3 0x6B5EEC)
#define FESPLASHSCREEN_TEXTURELOADED_CALLBACK ADDR(0x5B81E1) // push offset 0x5AB6D0 (eLoadStreamingTexture callback)
#define FESPLASHSCREEN_HIDE_HD_GROUP ADDR(0x5B8257) // FE::Object::SetVisibility(HD_GROUP, false)
#define FESPLASHSCREEN_SET_START_PROMPT ADDR(0x5B82F6) // FEngSetLanguageHash(Package, START_CLICK, MENU_SPLASH_START_PROMPT_PC)
#define HD_SCREEN_HEIGHT 720

struct FESplashScreen
{
	void* vtable;
	DWORD gap4[2];
	const char* PackageFilename;
	BYTE MenuScreenRest[24];
	bool mPlaySounds; // 40, NotifySoundMessage
	Hash mBGTexture; // 44, XENON_WS_SPLASH_SCREEN(_SPANISH)
};

static_assert(offsetof(FESplashScreen, PackageFilename) == 12);
static_assert(offsetof(FESplashScreen, mBGTexture) == 44);

void __cdecl FESplashScreen_TextureLoaded(FESplashScreen* Screen);
void __cdecl FESplashScreen_SetHDGroupVisibility_Hook(FEObject* Object, bool Visible);
void __cdecl FESplashScreen_SetStartPrompt_Hook(const char* PackageName, Hash Object, Hash LanguageHash);
inline injector::hook_back<void(__cdecl*)(FESplashScreen* Screen)> hb_FESplashScreen_TextureLoaded; // 0x5AB6D0
inline injector::hook_back<void(__cdecl*)(const char* PackageName, Hash Object, Hash LanguageHash)> hb_FESplashScreen_SetStartPrompt;
