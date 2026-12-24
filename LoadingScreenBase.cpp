#include "stdafx.h"
#include "LoadingScreenBase.h"
#include "CarLoader.h"
#include "DALIDs.h"
#include "Settings.h"
#include "VideoSettings.h"
#include "UserProfile.h"
#include "FEManager.h"
#include "ArcadeCareer.h"
#include "ArcadePresets.h"
#include "DebugLog.h"
#include "GlobalVariables.h"
#include "ResourceFiles.h"
#include "ScreenPrintf.h"
#include "DALManager.h"
#include "PVehicle.h"
#include "MenuScreen.h"

// 0x58E073, 0x58E2CE, 0x58E45D (LoadingScreenBase::~LoadingScreenBase)
// QuickGame waits for the loading screen to fade out before the simulation starts (loading state 8).
// Going to free roam, the FE's loading screen is destroyed with the FE and the in-game one (GVRLoading*.fng) is popped by GRaceStatus::SetRoaming,
// neither is asked to fade out, so the flag was never set and the game waited forever in WaitForSimulation. A loading screen that's gone can't fade out anymore, count it as done.
void __fastcall LoadingScreenBase_Destructor_Hook(void* LoadingScreen)
{
	hb_LoadingScreenBase_Destructor.fun(LoadingScreen);
	*(bool*)_LoadingScreenFadedOut = true;
}

// --- Loading screens ---

// The _wide GVR loading screens (and the boot loading bar's place): GVR's cabinet -width of 1280 or more with FixHUD = 0, the widescreen option with FixHUD = 1 (always with 2)
bool __cdecl IsLoadingScreenWide()
{
	if (!IsHUDFixed()) return *(bool*)_GvrCabinetWidthArg && atoi((const char*)_GvrCabinetWidth) >= 1280;
	return IsWidescreen();
}

// PC's FELoadingScreenSelector::GetTipLevel (0x5E0FD0): the tier of the career car, or the quick race car
static unsigned int GetTipLevel()
{
	int CareerActive = 0, Handle = -1;
	DALManager_GetInt((void*)_gTheDALManager, DAL_CAREER_IS_CURRENTLY_ACTIVE, &CareerActive, -1, -1, -1);
	DALManager_GetInt((void*)_gTheDALManager, CareerActive ? DAL_CAREER_CAR : DAL_FEVEHICLE_QUICK_RACE_CAR_HANDLE, &Handle, -1, -1, -1);

	int Tier = 1;
	UserProfile* Profile = GetUserProfile(0);
	FECarRecord* CarRecord = Profile && Handle != -1 ? FEPlayerCarDB_GetCarRecordByHandle(&Profile->mCarStable, Handle) : nullptr;
	if (CarRecord)
	{
		BYTE PVehicle[16]; // Attrib::Gen::pvehicle: collection, layout
		PVehicle_Construct(PVehicle, CarRecord->VehicleKey, 0);
		if (*(void**)PVehicle) Tier = *(int*)(*(BYTE**)(PVehicle + 4) + PVEHICLE_LAYOUT_TIER);
		PVehicle_Destruct(PVehicle);
	}
	return Tier == 2 ? 4 : Tier == 3 ? 8 : 2;
}

// PC's FELoadingScreenSelector::GetARandomTipScreen (0x5E3320) without the online tips
static int GetARandomTipScreen(int Direction)
{
	int CareerStarted = 0;
	DALManager_GetInt((void*)_gTheDALManager, DAL_CAREER_STARTED, &CareerStarted, -1, -1, -1);
	unsigned int TipLevel = CareerStarted ? GetTipLevel() : Direction == LS_LOADING_GAME_FROM_FE ? 2 : 0;

	unsigned int Category = 0;
	int FreeRoam = 0, Career = 0, QuickRace = 0;
	DALManager_GetInt((void*)_gTheDALManager, DAL_EVENT_IS_IN_FREE_ROAM, &FreeRoam, -1, -1, -1);
	DALManager_GetInt((void*)_gTheDALManager, DAL_EVENT_IS_CAREER, &Career, -1, -1, -1);
	DALManager_GetInt((void*)_gTheDALManager, DAL_EVENT_IS_QUICK_RACE, &QuickRace, -1, -1, -1);
	if (FreeRoam) Category = 2;
	else if (Career) Category = 4;
	else if (QuickRace) Category = 8;

	unsigned int DirectionFlag = Direction == LS_LOADING_GAME_FROM_FE ? 0x200 : 0x100;
	GameTipInfo* Tips = (GameTipInfo*)_GameTipInfoTable;
	int Candidates[NUM_GAME_TIPS], Count = 0;
	for (int i = 0; i < NUM_GAME_TIPS; i++)
		if (i != GAME_TIP_CONTROLLER_CONFIG && (TipLevel & Tips[i].TipLevel) && (Category & Tips[i].Category) && (DirectionFlag & Tips[i].Flags)) Candidates[Count++] = i;
	return Count ? Candidates[bRandom(Count)] : GAME_TIP_NONE;
}

// GVR's screens for this load: always with LoadingScreens 0, never with 2; with 1 for Arcade Career races (into and out of them) and with -race/-career
static bool UseGVRLoadingScreen()
{
	if (LoadingScreens == LOADINGSCREENS_GVR) return true;
	if (LoadingScreens == LOADINGSCREENS_PC) return false;
	return HasRaceArgument || ArcadeCareer::IsRaceActive();
}

static bool LoadingScreenPicked = false; // A load picked its screen (before that, the boot picture follows UseGVRLoadingScreen)
static bool GVRLoadingScreenUp = false; // The last pick was GVR's
static char BootPackageName[LOADINGSCREENPACKAGENAME_SIZE]; // GVR's boot pick, for GVRLoadingScreenPick 0
static char BootTextureName[GVRLOADINGSCREENTEXTURENAME_SIZE];

static bool IsGVRLoadingScreenUp()
{
	return LoadingScreenPicked ? GVRLoadingScreenUp : UseGVRLoadingScreen();
}

// GVR's front end loading draws its picture itself from the texture GVRLoadingBar_Create took at boot: give it the picked screen's texture
static void UpdateGVRLoadingScreenTexture()
{
	const char* Name = (const char*)_GvrLoadingScreenTextureName;
	TextureInfo* Info = (TextureInfo*)GetTextureInfo(FEHashUpper(Name), 0, 0);
	void* Texture = Info && Info->PlatInfo ? Info->PlatInfo->pD3DTexture : nullptr;
	if (Texture) *(void**)_GvrLoadingScreenTexture = Texture;
	DebugLog("LoadingScreens: %s, texture %s %s", (const char*)_LoadingScreenPackageName, Name, !Info ? "not loaded" : Texture ? "used" : "has no D3D texture");
}

// 0x61FE05 (ELoadingScreenOn, before pushing the loading screen package): GVR picks its loading screen once a launch (GvrSelectLoadingScreenPackage from
// InitializeEverything) and its tip at random (5 or 6). GVRLoadingScreenPick 1 picks GVR's screen again for every load (career boss/time/score screens per race).
// PC's screens are picked like PC's FELoadingScreenSelector: Loading_Tips.fng with a tip for the car tier and race kind, Loading.fng without one.
int __cdecl ELoadingScreenOn_PickTip_Hook(int Direction)
{
	if (!LoadingScreenPicked)
	{
		strcpy_s(BootPackageName, (const char*)_LoadingScreenPackageName);
		strcpy_s(BootTextureName, (const char*)_GvrLoadingScreenTextureName);
		LoadingScreenPicked = true;
	}

	GVRLoadingScreenUp = UseGVRLoadingScreen();
	if (!GVRLoadingScreenUp)
	{
		FEStateManager* FEManager = *(FEStateManager**)_FEManager_mInstance;
		int Tip = FEManager && FEManager->mEntryPoint == 1 ? GAME_TIP_NONE : GetARandomTipScreen(Direction);
		strcpy_s((char*)_LoadingScreenPackageName, LOADINGSCREENPACKAGENAME_SIZE, Tip == GAME_TIP_NONE ? "Loading.fng" : "Loading_Tips.fng");
		DebugLog("LoadingScreens: %s, tip %d (%s)", (const char*)_LoadingScreenPackageName, Tip, ((GameTipInfo*)_GameTipInfoTable)[Tip].Name);
		return Tip;
	}

	if (GVRLoadingScreenPick == GVRLOADINGSCREENPICK_EVERY_LOAD) GvrSelectLoadingScreenPackage();
	else
	{
		strcpy_s((char*)_LoadingScreenPackageName, LOADINGSCREENPACKAGENAME_SIZE, BootPackageName);
		strcpy_s((char*)_GvrLoadingScreenTextureName, GVRLOADINGSCREENTEXTURENAME_SIZE, BootTextureName);
	}
	UpdateGVRLoadingScreenTexture();
	return GvrLoadingScreen_PickTip(Direction);
}

// 0x6DD1AA, 0x6DD8D8 (GVR's picture) and 0x6DD1AF, 0x6DD8DD, 0x6DD7DC (GVR's loading bar): drawn by the engine over everything, not with PC's screens
void __cdecl GVRLoadingScreen_Render_Hook()
{
	if (IsGVRLoadingScreenUp()) GVRLoadingScreen_Render();
}

void __cdecl GVRLoadingBar_Render_Hook()
{
	if (IsGVRLoadingScreenUp()) GVRLoadingBar_Render();
}

// LoadingScreenBase::LoadingScreenBase sets up LOADING_TEXT and LOADING_GENERIC_MESSAGE ("GLOBALVR PRESENTS") without checking for them:
// only GVR's screens have them, PC's crashed
static bool __cdecl HasGVRLoadingTexts(MenuScreen* Screen)
{
	return FEngFindObject(Screen->PackageFilename, bStringHash("LOADING_TEXT")) && FEngFindObject(Screen->PackageFilename, bStringHash("LOADING_GENERIC_MESSAGE"));
}

// 0x58E11C (LoadingScreenBase::LoadingScreenBase, esi = the screen, dl = LoadingScreenFadedOut)
void __declspec(naked) LoadingScreenBase_TextsCodeCave()
{
	__asm
	{
		mov byte ptr ds:[_LoadingScreenFadedOut], dl
		push esi
		call HasGVRLoadingTexts
		add esp, 4
		test al, al
		jz NoTexts
		push LOADINGSCREENBASE_TEXTS_SETUP
		retn
	NoTexts:
		push LOADINGSCREENBASE_TEXTS_DONE
		retn
	}
}
