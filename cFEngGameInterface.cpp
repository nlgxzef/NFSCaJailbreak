#include "stdafx.h"
#include "cFEngGameInterface.h"
#include "ScreenPrintf.h"
#include "Settings.h"
#include "GlobalVariables.h"
#include "WidescreenHUD.h"
#include "Interfaces.h"
#include "GRaceStatus.h"
#include "DebugLog.h"
#include "Attrib.h"
#include "CameraMover.h"

// ResetScreenPrintf (PS3): count the items' lifetimes down, hide the ones that ran out.
// The ones still shown are marked dirty too, so their polys are rebuilt with the fonts loaded now instead of the cached ones.
static void ResetScreenPrintf()
{
	unsigned int Ticker = bGetTicker();
	float Elapsed = bGetTickerDifference(LastResetTicker, Ticker) * 0.001f;
	LastResetTicker = Ticker;

	for (auto& Item : ScreenPrintItemTable)
	{
		if (Item.Lifetime < 0.0f) continue;
		Item.Lifetime -= Elapsed;
		if (Item.pFEString) SetObjectVisibility(Item.pFEString, Item.Lifetime >= 0.0f);
	}
}

// 0x8BAF88 (FEngHideConsoleObjects vtable, Callback): PS3's FEngHidePCObjects, the console objects stay and the PC ones are hidden.
// Hidden like FEngHideConsoleObjects does it.
bool __fastcall FEngHidePCObjects_Callback(void*, void*, FEObject* Object)
{
	if (!(Object->Flags & FEOBJECT_FLAG_PC_ONLY)) return true;
	Object->Flags |= FEOBJECT_FLAG_HIDDEN | FEOBJECT_FLAG_DIRTY;
	Object->Flags &= ~FEOBJECT_FLAG_10000000;
	return true;
}

// 0x8BAF3C (cFEngGameInterface vtable, EndPackageRendering; empty in the arcade build): PS3 resets ScreenPrintf after drawing its package
void __fastcall cFEngGameInterface_EndPackageRendering_Hook(void*, void*, FEPackage* Package)
{
	static Hash ScreenPrintfHash = FEHashUpper(SCREENPRINTF_PACKAGE); // PS3: 0x80474DFB
	if (Package && Package->nameHash == ScreenPrintfHash) ResetScreenPrintf();
}
