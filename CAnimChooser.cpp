#include "stdafx.h"
#include "DALIDs.h"
#include "Game.h"
#include "GRaceStatus.h"
#include "Interfaces.h"
#include "PresetCar.h"
#include "GCareer.h"
#include "ArcadeCareer.h"
#include "DebugLog.h"
#include "CodeCaves.h"
#include "Settings.h"
#include "PVehicle.h"
#include "FEngHud.h"
#include "InGameFunctions.h"
#include "ScreenPrintf.h"
#include "ArcadePresets.h"
#include "VideoSettings.h"
#include "GlobalVariables.h"
#include "UserProfile.h"
#include "FEOptionsStateManager.h"
#include "DALManager.h"
#include "CAnimChooser.h"

// 0x43ED20 (CAnimChooser::PlayerWon)
bool CAnimChooser_PlayerWon()
{
	int PlayerWon = 0;
	DALManager_GetInt((void*)_gTheDALManager, DAL_PLAYER_DID_PLAYERS_CREW_WIN, &PlayerWon, -1, -1, -1);
	return PlayerWon == 1;
}
