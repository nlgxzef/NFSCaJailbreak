#include "stdafx.h"
#include "FEBootFlowStateManager.h"
#include "ArcadeCareer.h"
#include "GlobalVariables.h"
#include "DebugLog.h"
#include "Settings.h"
#include "ScreenPrintf.h"
#include "LoadingScreenBase.h"
#include "cFEng.h"

// PS3's BootLoadingScreen: loading_boot.fng, with NFS07_LOGO_SPANISH on the logo for Spanish
static void BootLoadingScreen()
{
	void* FEng = *(void**)_FEngManager;
	if (!cFEng_IsPackagePushed(FEng, LOADING_BOOT_PACKAGE)) cFEng_QueuePackagePush(FEng, LOADING_BOOT_PACKAGE, 0);
	FEManager_Update();
	if (GetCurrentLanguage() == LANGUAGE_SPANISH)
	{
		FEObject* Logo = (FEObject*)FEngFindObject(LOADING_BOOT_PACKAGE, LOADING_BOOT_LOGO);
		if (Logo) FEImage_SetTextureHash(Logo, bStringHash("NFS07_LOGO_SPANISH"));
	}
	// At boot GVR's loading bar is up and GameFlowState is under 3, so eRenderFrame would only draw GVR's picture and bar (nothing with PC's loading screens): draw the front end for this frame
	bool GvrLoadingBarIsValid = *(bool*)_GvrLoadingBarIsValid;
	*(bool*)_GvrLoadingBarIsValid = false;
	eRenderFrame();
	*(bool*)_GvrLoadingBarIsValid = GvrLoadingBarIsValid;
	DebugLog("ConsoleBoot: %s shown", LOADING_BOOT_PACKAGE);
}

// 0x652AD8 (InitializeEverything): the boot loading screen, once the global data is loaded
void __cdecl BootLoadingScreen_Hook()
{
	LoadGlobalChunks();
	BootLoadingScreen();
}
