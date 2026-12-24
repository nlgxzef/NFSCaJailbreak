#include "stdafx.h"
#include "CodeCaves.h"
#include "DALIDs.h"
#include "ArcadeCareer.h"
#include "CustomStrings.h"
#include "Settings.h"
#include "UserProfile.h"
#include "VideoSettings.h"
#include "DebugLog.h"
#include "ScreenPrintf.h"
#include "PCFNGs.h"
#include "ArcadePresets.h"
#include "Game.h"
#include "GRaceStatus.h"
#include "GvrCheckpointManager.h"
#include "MemcardManager.h"
#include "CarSelectFilters.h"
#include "ChallengeSlot.h"

// 0x8C6E78 (ChallengeSlot vtable, Update): completed Arcade Career tiles in the info outline color instead of the Challenge Series tier (bronze/silver/gold) colors
void __fastcall ChallengeSlot_Update_Hook(ChallengeSlot* Slot, void*, ArrayDatum* Datum, bool IsSelected, FEObject* Cursor)
{
	// The cell's own color, before anything colored it: the INIT script (not completed) has no color track,
	// so a tile scrolled from a completed event to another one kept the completed color.
	static std::map<FEObject*, FEColor> CellColors;
	if (Slot && Slot->m_pCell && Slot->m_pCell->pData && !CellColors.count(Slot->m_pCell)) CellColors[Slot->m_pCell] = Slot->m_pCell->pData->Col;

	hb_ChallengeSlot_Update.fun(Slot, Datum, IsSelected, Cursor);
	if (!Slot || !Datum) return;

	// ChallengeSlot::Update (0x5AD7A0, PS3 0x69B078 too) hides the check mark and the cell of a slot without an event, but a slot that gets an event
	// again only has their scripts run (CHECKED/HIDE, COMPLETE/INIT): after scrolling, the completed tiles' background and stars stayed hidden.
	if (Slot->m_pCell) FEObject_SetVisible(Slot->m_pCell, true);
	if (Slot->m_pCheckMark) FEObject_SetVisible(Slot->m_pCheckMark, Datum->checked);
	if (Slot->m_pEventIcon) FEObject_SetVisible(Slot->m_pEventIcon, !Datum->locked);
	if (!ArcadeCareer::Active) return;
	if (!Datum->checked)
	{
		auto Original = CellColors.find(Slot->m_pCell);
		if (Slot->m_pCell && Slot->m_pCell->pData && Original != CellColors.end())
		{
			FEColor CellColor = Original->second;
			CellColor.a = Slot->m_pCell->pData->Col.a; // Keep the script's transparency
			FEObject_SetColor(Slot->m_pCell, &CellColor, false);
		}
		return;
	}

	FEColor CellColor = FECOLOR_INFO_OUTLINE;
	FEColor StarColor = FECOLOR_COMPLETED_STAR;
	if (Slot->m_pCell)
	{
		if (Slot->m_pCell->pData) CellColor.a = Slot->m_pCell->pData->Col.a; // Keep the script's transparency
		FEObject_SetColor(Slot->m_pCell, &CellColor, false);
	}
	if (Slot->m_pCheckMark) FEObject_SetColor(Slot->m_pCheckMark, &StarColor, false); // Opaque: the checked script starts transparent, so its current alpha hid the star
}
