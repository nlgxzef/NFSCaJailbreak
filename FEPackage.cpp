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
#include "FEObject.h"
#include "FEPackage.h"

// 0x5495BF, 0x5495EF, 0x54974F (FEngFindObject, FEngFindGroup, FEngFindImage)
FEObject* __fastcall FEPackage_FindObjectByHash_Hook(FEPackage* Package, void*, Hash NameHash)
{
	FEObject* Object = hb_FEPackage_FindObjectByHash.fun(Package, NameHash);
	if (!Object && PCFNGs_IsPCPackage(Package)) Object = PCFNGs::GetStandIn(Package, NameHash);
	return Object;
}
