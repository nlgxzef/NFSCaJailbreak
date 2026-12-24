#include "stdafx.h"
#include "DALIDs.h"
#include "DebugLog.h"
#include "Settings.h"
#include "Interfaces.h"
#include "GRaceStatus.h"
#include "FEngHud.h"
#include "ScreenPrintf.h"
#include "FEBootFlowStateManager.h"
#include "cFEng.h"

// TEMPORARY: 0x5938E0 (cFEng::QueuePackageMessage)
void __fastcall cFEng_QueuePackageMessage_LogHook(void* cFEng, void*, Hash Message, void* Object, FEPackage* Package, int Arg4, int Arg5)
{
	DebugLog_PackageMessage(Message, Package, _ReturnAddress());
	hb_cFEng_QueuePackageMessage.fun(cFEng, Message, Object, Package, Arg4, Arg5);
}
