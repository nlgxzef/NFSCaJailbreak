#include "stdafx.h"
#include "PCFNGs.h"
#include "InGameFunctions.h"
#include "Settings.h"
#include "DebugLog.h"
#include "UserProfile.h"
#include "ArcadeCareer.h"
#include "CustomStrings.h"
#include "Interfaces.h"
#include "ScreenPrintf.h"
#include "GlobalVariables.h"
#include "LeaderBoard.h"

// 0x8C3DC4 (LeaderBoard vtable, Update): GVR hides the leaderboard, the PC HUD shows it like PC
void __fastcall LeaderBoard_Update_Hook(void* LeaderBoard, void*, void* Player)
{
	hb_LeaderBoard_Update.fun(LeaderBoard, Player);
	if (!Player) return; // Its update without a player hides it on PC too

	const char* PackageName = *(const char**)((BYTE*)LeaderBoard + HUDELEMENT_PACKAGENAME);
	if (!PackageName || !PCFNGs_IsPCPackage((FEPackage*)FEngFindPackage(PackageName))) return;
	FEObject* Group = *(FEObject**)((BYTE*)LeaderBoard + LEADERBOARD_GROUP);
	if (Group) FEObject_SetVisibility(Group, true);
}
