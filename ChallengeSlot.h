#pragma once

#include "ArcadeCareer.h"
#include "Defines.h"
#include "FEObject.h"

// PS3: ChallengeSlot : ArraySlot (Arcade: vtable first)
struct ChallengeSlot
{
	void* vtable;
	BYTE Node[8]; // bTNode<ArraySlot>
	FEObject* FEngObject;
	void* scripts; // ArrayScripts*
	FEObject* m_pLockGroup;
	FEObject* m_pEventIcon;
	FEObject* m_pSoloIcon;
	FEObject* m_pCrewIconGroup;
	FEObject* m_pCheckMark;
	FEObject* m_pCell;
};
static_assert(offsetof(ChallengeSlot, m_pCell) == 0x28);

#define _ChallengeSlot_Update ADDR(0x8C6E78) // ChallengeSlot vtable: CELL_1_n gets the COMPLETE script (tier color), CHECK_MARK_n the checked one (bronze/silver/gold star)

inline injector::hook_back<void(__thiscall*)(ChallengeSlot*, ArrayDatum*, bool, FEObject*)> hb_ChallengeSlot_Update;
void __fastcall ChallengeSlot_Update_Hook(ChallengeSlot* Slot, void*, ArrayDatum* Datum, bool IsSelected, FEObject* Cursor);
