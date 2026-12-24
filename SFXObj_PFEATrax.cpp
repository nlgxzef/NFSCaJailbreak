#include "stdafx.h"
#include "CodeCaves.h"
#include "EAXSound.h"
#include "GRaceStatus.h"
#include "Interfaces.h"
#include "GlobalVariables.h"
#include "Settings.h"
#include "DebugLog.h"
#include "VideoSettings.h"
#include "DALIDs.h"
#include "FEngHud.h"
#include "ScreenPrintf.h"
#include "WidescreenHUD.h"
#include "Attrib.h"
#include "CameraMover.h"
#include "DALManager.h"
#include "SFXObj_PFEATrax.h"

static bool IsEATraxOn()
{
	int EATraxMode = 0;
	DALManager_GetInt((void*)_gTheDALManager, DAL_OPTIONS_EA_TRAX_MODE, &EATraxMode, -1, -1, -1);
	return EATraxMode != 0;
}

// [Fixes] EATraxOffFix: GVR's version picks licensed songs in every race, even with the EA Trax option off. SFXObj_PFEATrax::UpdateParams (0x50D320)
// then switches to ambience like PC, and the next refresh back to licensed starts the next song: every frame, so the HUD's song info goes through
// every song. Races get ambience instead, like PC's race types that play licensed songs.
static char RefreshAndSetPFSTATE_GVR(void* PFEATrax, int State, GRaceParameters* RaceParameters)
{
	if (EATraxOffFix && RaceParameters && !(State & PFSTATE_BUSY) && !GRaceParameters_GetIsDDayRace(RaceParameters) && !IsEATraxOn())
		return State == PFSTATE_AMBIENCE ? 1 : SFXObj_PFEATrax_SetPFSTATE(PFEATrax, PFSTATE_AMBIENCE);
	return hb_SFXObj_PFEATrax_RefreshAndSetPFSTATE.fun(PFEATrax);
}

// Port of PC SFXObj_PFEATrax::RefreshAndSetPFSTATE's race type table (0x53E1E0). GVR's version handles everything else the same: busy (state 0x40), no race, D-Day.
char __fastcall SFXObj_PFEATrax_RefreshAndSetPFSTATE_Hook(void* PFEATrax, void*)
{
	int State = ((SFXObj_PFEATrax*)PFEATrax)->m_PFState;
	GRaceStatus* RaceStatus = GetRaceStatus();
	GRaceParameters* RaceParameters = RaceStatus ? RaceStatus->mRaceParms : nullptr;
	if (PCRaceMusic == PCRACEMUSIC_OFF || (PCRaceMusic == PCRACEMUSIC_OPTION && !GetComposedMusic())) return RefreshAndSetPFSTATE_GVR(PFEATrax, State, RaceParameters); // GVR's licensed songs
	if ((State & PFSTATE_BUSY) || !RaceParameters || GRaceParameters_GetIsDDayRace(RaceParameters))
		return hb_SFXObj_PFEATrax_RefreshAndSetPFSTATE.fun(PFEATrax);

	switch (GRaceParameters_GetRaceType(RaceParameters))
	{
	case -1: case 4: case 6: case 9: case 10: case 14: case 16:
		return SFXObj_PFEATrax_SetPFSTATE(PFEATrax, IsEATraxOn() ? PFSTATE_LICENSED : PFSTATE_AMBIENCE);
	case 0: // Sprint
		if (GRaceParameters_GetIsCanyonSprintRace(RaceParameters)) return SFXObj_PFEATrax_SetPFSTATE(PFEATrax, PFSTATE_CANYON);
		return SFXObj_PFEATrax_SetPFSTATE(PFEATrax, PFSTATE_CREW);
	case 1: case 5: case 15:
		return SFXObj_PFEATrax_SetPFSTATE(PFEATrax, PFSTATE_CREW);
	case 8:
		if (!GRaceParameters_GetIsPursuitRace(RaceParameters) || State == PFSTATE_PURSUIT) return 1; // PC: the pursuit music doesn't restart
		return SFXObj_PFEATrax_SetPFSTATE(PFEATrax, PFSTATE_PURSUIT);
	case 11: case 12:
		return SFXObj_PFEATrax_SetPFSTATE(PFEATrax, PFSTATE_AMBIENCE);
	case 13:
		return SFXObj_PFEATrax_SetPFSTATE(PFEATrax, PFSTATE_CANYON);
	default:
		return 1;
	}
}
