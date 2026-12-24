#include "stdafx.h"
#include "DALIDs.h"
#include "DebugLog.h"
#include "Settings.h"
#include "Interfaces.h"
#include "GRaceStatus.h"
#include "FEngHud.h"
#include "ScreenPrintf.h"
#include "INIS.h"

// TEMPORARY: 0x70D61E, log who creates an NIS
void* __fastcall INIS_Construct_Log(void* NIS, void*, void* Param)
{
	DWORD* Stack = (DWORD*)_AddressOfReturnAddress();
	char Callers[256] = "";
	int Found = 0;
	for (int i = 0; i < 256 && Found < 14; i++)
		if (Stack[i] > 0x401000 && Stack[i] < 0x8A0000) { sprintf_s(Callers + strlen(Callers), sizeof(Callers) - strlen(Callers), " %08X", Stack[i]); Found++; }
	DebugLog("NIS created:%s", Callers);
	return hb_INIS_Construct.fun(NIS, Param);
}
