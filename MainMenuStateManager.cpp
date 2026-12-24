#include "stdafx.h"
#include "MainMenuStateManager.h"
#include "FEManager.h"

// 0x5A469F (main menu state manager destructor, DALManager::SetInt(17256, seconds in main menu))
// Writes to the user profile, which is already freed during FE shutdown. The access violation aborts CloseEverything
// ("APPLICATION ERROR CATCH IN SHUTDOWN") and the half freed lists crash again in static destructors at exit.
bool __fastcall MainMenuStateManager_SetTimeInMenu_Hook(void* DALManager, void*, int ValueID, int Value, int Arg1, int Arg2, int Arg3)
{
	if (IsFEShuttingDown) return false;
	return hb_MainMenuStateManager_SetTimeInMenu.fun(DALManager, ValueID, Value, Arg1, Arg2, Arg3);
}

// 0x5A46A4 (main menu state manager destructor, online check before reading the user profile session timer)
bool MainMenuStateManager_IsOnline_Hook()
{
	if (IsFEShuttingDown) return false;
	return hb_MainMenuStateManager_IsOnline.fun();
}
