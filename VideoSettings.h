#pragma once

#include "DALIDs.h"
#include "InGameFunctions.h"
#include "Attrib.h"
#include "Languages.h"

struct TimeOfDayBrightness
{
	float MainView, CarEnvMap, RoadReflection, CarSH, CarEnvMapScenery;
};

struct eTimeOfDayLighting;

extern std::filesystem::path GameDirectory;
const std::filesystem::path& GetCustomUserFilesDirectory(); // CustomUserFilesDirectoryInGameDir's folder in place of Documents, empty = not used
std::filesystem::path GetUserFilesDirectory();

struct bVector4
{
	float x, y, z, w;
};

// eTimeOfDayLighting::eLightingParams (PS3 symbols; the arcade adds a vector at 0x90, from the timeofdaylighting layout's +64)
struct eLightingParams
{
	bVector4 DiffuseColour;
	bVector4 AmbientColour;
	bVector4 SpecularColour;
	bVector4 CarShadowColour;
	float CarSpecScale;
	float EnvSkyBrightness;
	float pad48[2];
	bVector4 FogSkyColour;
	bVector4 FogHazeColour;
	float FogSkyColourScale;
	float FogHazeColourScale;
	float FogInLightScatter;
	float FogSunFalloff;
	float FogDistanceScale;
	float pad84[3];
	bVector4 Unknown90;
};

static_assert(sizeof(eLightingParams) == 0xA0);

// timeofdaylighting sets (8 on PC and the arcade, 5 on PS3): eTimeOfDayLighting::Update lerps clear and overcast by OvercastValue, then high and low sun by SunBlend
enum eTimeOfDayLightingSet
{
	TODLIGHTING_SUNNY,               // High sun, visual treatment on
	TODLIGHTING_DUSK_SUNNY,          // Low sun
	TODLIGHTING_OVERCAST,
	TODLIGHTING_DUSK_OVERCAST,
	TODLIGHTING_SUNNY_NOVT,          // Visual treatment off
	TODLIGHTING_DUSK_SUNNY_NOVT,
	TODLIGHTING_OVERCAST_NOVT,
	TODLIGHTING_DUSK_OVERCAST_NOVT,
	NUM_TODLIGHTING_SETS
};

#define SETFOG ADDR(0x6E84C0) // void __thiscall (Fog*, eEffect*): cfFogEnable, cvFogValue, cvFogColour, FogColor from the zone fog (sub_6E8400)
#define SETFOG_CALL ADDR(0x6DB7BB) // render setup

#define _FogCurrentBrightness ADDR(0x9D9248) // float: cvVertexPowerBrightness.y while a view renders (PC: 0xA650E0)
#define _MainViewBrightness ADDR(0x9D7E74) // float 2.0: FogCurrentBrightness for the player view's sky (PC: 0xA63D20)
#define _CarEnvMapBrightness ADDR(0x9D7E70) // float 0.6: for the car reflection views (PC: 0xA63D1C)
#define _RoadReflectionBrightness ADDR(0x9D7E6C) // float 2.0: for the road reflection view (PC: 0xA63D18)
#define _gIngameContastBrightness ADDR(0x9E0304) // float[4] cvVertexPowerBrightness in game (x 2.0, y = FogCurrentBrightness, w 0.4) (PC: 0xA6C204)
#define _CarSHBrightness ADDR(0x9499DC) // float 0.889: the car lighting's spherical harmonics constant term (PC: 0x9EA968)
#define _CarEnvMapSceneryBrightness ADDR(0x9D7E64) // float 1.25: FogCurrentBrightness for the car reflection views' scenery (sub_6DAFC0)

// The view brightness above only lights the sky (sub_6DABE0 sets it around the sky's render). The scenery after it gets a fixed
// "mov FogCurrentBrightness, 1.0": the world shaders' vertex colour is pow(colour, cvVertexPowerBrightness.x) * .y, so these are
// the world's brightness. Their float immediates (instruction + 6):
inline const DWORD WorldBrightnessImmediates[] =
{
	ADDR(0x6DB138) + 6, // ePostCullRenderFrame: the player view
	ADDR(0x6DAEEC) + 6, // sub_6DAEB0: the rear view mirror (EVIEW_PLAYER1_RVM)
	ADDR(0x6DB0E2) + 6, // sub_6DAFC0: after the car reflection views
};

#define SETUPTIMEOFDAY ADDR(0x5F6770) // void __thiscall GRaceParameters::SetupTimeOfDay(): the race's TimeOfDay (0x9DFF3C3D) when it's 0 or more (PC: 0x63F540)
#define SETUPTIMEOFDAY_CALL_STARTUPRACE ADDR(0x5FB6BC) // GRaceDatabase::SetStartupRace
#define SETUPTIMEOFDAY_CALL_2 ADDR(0x5FFBB8)
#define SETCURRENTTIMEOFDAY ADDR(0x777730) // void __cdecl SetCurrentTimeOfDay(float) (PC: 0x7F13D0)
#define SETCURRENTTIMEOFDAY_CALL_SETUP ADDR(0x5F67CC) // GRaceParameters::SetupTimeOfDay
#define SETCURRENTTIMEOFDAY_CALL_LUA ADDR(0x601C4A) // Game_SetTimeOfDay (Lua Game.SetCurrentTimeOfDay): the activity's race time, when it has one
#define SETCURRENTTIMEOFDAY_CALL_CARLOT ADDR(0x6016E8) // Game_JumpToCarLot: 0
#define SETCURRENTTIMEOFDAY_CALL_SAFEHOUSE ADDR(0x6019B2) // Game_DoSafeHouseIntro: 0
#define LUA_GAME_SETTIMEOFDAY_PUSH ADDR(0x61B907) // LuaBindery::BindCustomMethods: push offset Game_SetTimeOfDay

inline bool(__cdecl* DALPauseStates_ShouldPause)() = (bool(__cdecl*)())ADDR(0x47E850); // The game is paused (FEManager::Update blurs the scene then)

// [Display] TimeOfDayLighting, RandomTimeOfDay, StopTimeOfDayWhenPaused, TimeOfDayPreview
void InstallTimeOfDay();

// --- Screen modes ---
struct ScreenMode
{
	int Width;
	int Height;
	int RefreshRate;
};

#define MAX_SCREEN_MODES 256
extern std::vector<ScreenMode> ScreenModes;
extern int ScreenModeAvailable[MAX_SCREEN_MODES];
extern int ScreenModeRefreshRates[MAX_SCREEN_MODES];
extern int CustomScreenModeIndex;
int FindScreenMode(int Width, int Height);
bool GetCommandLineScreenSize(int* Width, int* Height);
void BuildScreenModeList();
#define SCREENMODE_DESKTOP 0
void SetCustomScreenSize(int Width, int Height);
void GetDesktopSize(int* Width, int* Height);
inline injector::hook_back<void(__thiscall*)(void* This, int* Width, int* Height)> hb_GetScreenSize;
void __stdcall GetScreenSize_Hook(int* Width, int* Height);
void __cdecl FEDrawMouseCursor_Hook(int, int);
extern int WindowMode;
bool IsBorderlessFullscreen();
#define MIN_WINDOW_WIDTH 320
#define MIN_WINDOW_HEIGHT 240
bool HasMovableWindow();
DWORD GetWindowStyleForMode();
void WriteJailbreakSetting(const char* Section, const char* Key, int Value);
bool LoadStoredSetting(const char* Section, const char* Name, int* Value); // Where the video settings go: the registry, or Settings.ini with WriteSettingsToFile
void SaveStoredSetting(const char* Section, const char* Name, int Value);
void SaveWindowPosition(int X, int Y);
HMONITOR GetGameMonitor();
RECT GetWindowRectForMode(int Width, int Height);
RECT GetPresentRect(HWND Window);
typedef HRESULT(__stdcall* D3DDevicePresent)(void* Device, const RECT* SourceRect, const RECT* DestRect, HWND DestWindowOverride, const void* DirtyRegion);
inline injector::hook_back<HRESULT(WINAPI*)(HWND, int, HANDLE, DWORD, LPSTR)> hb_SHGetFolderPathA;
HRESULT WINAPI SHGetFolderPathA_Hook(HWND hwnd, int csidl, HANDLE hToken, DWORD dwFlags, LPSTR pszPath);
extern D3DDevicePresent D3DDevice_Present;
HRESULT __stdcall D3DDevice_Present_Hook(void* Device, const RECT* SourceRect, const RECT* DestRect, HWND DestWindowOverride, const void* DirtyRegion);
void HookD3DDevicePresent();
extern bool ApplyingWindowMode;
void ApplyWindowMode(int Width, int Height);
void RequestDeviceReset();
void UpdateCustomSizeFromWindow(HWND Window);
extern WNDPROC GameWndProc;
extern bool WindowInSizeMove;
LRESULT CALLBACK GameWndProc_Hook(HWND Window, UINT Message, WPARAM wParam, LPARAM lParam);
inline injector::hook_back<decltype(&CreateWindowExA)> hb_CreateWindowExA;
HWND WINAPI CreateWindowExA_Hook(DWORD ExStyle, LPCSTR ClassName, LPCSTR WindowName, DWORD, int, int, int, int, HWND Parent, HMENU Menu, HINSTANCE Instance, LPVOID Param);
LONG WINAPI ShowGameWindow_Hook(HWND, int, LONG);
inline injector::hook_back<decltype(eResetDevice)> hb_ResetDevice;
void ResetDevice_Hook();
void SetWindowMode(int Mode);
inline injector::hook_back<void(__thiscall*)(void* This, int* Width, int* Height)> hb_GetScreenSize_ResetDevice;
void __fastcall GetScreenSize_ResetDevice_Hook(void* This, void*, int* Width, int* Height);

// --- Video settings (registry or file) ---
struct VideoSetting
{
	const char* Name;
	int* Value;
};

extern VideoSetting VideoSettingsList[];
#define VIDEOSETTINGS_REGISTRY_KEY "Software\\Electronic Arts\\Need for Speed Carbon Arcade"
#define VIDEOSETTINGS_INI_SECTION "Settings"
std::filesystem::path GetVideoSettingsFile();
void SelectScreenMode(int Width, int Height);
bool IsDisplayResolutionFromIni();
bool IsDisplayResolutionDesktop();
void LoadVideoSettings();
void SaveVideoSettings();
std::string LoadLanguageSetting(); // The language's file name, from the same place. Empty = none
void SaveLanguageSetting(const char* Language);
inline injector::hook_back<decltype(LoadDisplayConfig)> hb_LoadDisplayConfig;
void LoadDisplayConfig_Hook();
inline injector::hook_back<decltype(ClampVideoOptions)> hb_EngineInit_ClampVideoOptions;
void EngineInit_ClampVideoOptions_Hook();
inline injector::hook_back<decltype(sub_6CD210)> hb_eRenderFrame_TextureLod;
void __cdecl eRenderFrame_TextureLod_Hook();
bool IsVideoSettingID(int ID);
bool GetDefaultWidescreen();
bool IsWidescreen();
bool IsRacing();
bool IsHUDFixed();
bool IsHUDWidescreen();
void SetWidescreen(bool Widescreen);

// --- Time of day (DAL 5004) ---

// The option ("Time of Night") has a widget but no DAL value on any platform (PS3's DALOptions::Get/SetTimeOfDay are stubs).
// Read and set eTimeOfDayLighting's current time, the game keeps moving it from there, races set their own when they start.

#define TIME_OF_DAY_DEFAULT 0.45f // eTimeOfDayLighting::eTimeOfDayLighting
#define TIME_OF_DAY_FE_LABEL 0x1E726D2A // FeOptionsScreen::AddDalOption (0x568370), DAL 5004: the option's name
#define TIME_OF_DAY_OPTION_STEP 0.01f // FeOptionsScreen::AddDalOption, DAL 5004 has 0.1, ExtraVideoOptions moves the game's 0 - 1 sliders by 0.01 ([TimeOfDay] OptionStep's default)
float* GetCurrentTimeOfDay();

void SetRandomTimeOfDay(const char* Reason);

void SetTimeOfDayPicked();

extern bool TimeOfDaySetByRace;

float GetTimeOfDayCurve(float TimeOfDay, float Night, float Morning, float Look = 1.0f);

eTimeOfDayLighting* GetTimeOfDayLightingInWorld();

extern bool TimeOfDayPickedForLoad;

extern TimeOfDayBrightness GameBrightness;
