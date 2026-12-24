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
#include "SpeedBreakerMeter.h"

// 0x8C36F0 (SpeedBreakerMeter vtable, Update): GVR hides the meter, the PC HUD shows it like PC
void __fastcall SpeedBreakerMeter_Update_Hook(void* Meter, void*, void* Player)
{
	hb_SpeedBreakerMeter_Update.fun(Meter, Player);

	const char* PackageName = *(const char**)((BYTE*)Meter + HUDELEMENT_PACKAGENAME);
	if (!PackageName || !PCFNGs_IsPCPackage((FEPackage*)FEngFindPackage(PackageName))) return;
	for (int Offset : { SPEEDBREAKERMETER_GROUP, SPEEDBREAKERMETER_OBJECT, SPEEDBREAKERMETER_BAR })
	{
		FEObject* Object = *(FEObject**)((BYTE*)Meter + Offset);
		if (Object) FEObject_SetVisibility(Object, true);
	}
}
