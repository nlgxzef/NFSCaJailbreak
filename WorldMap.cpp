#include "stdafx.h"
#include "WorldMap.h"
#include "PCFNGs.h"

static void SetEventIDVisibility(bool Visible)
{
	FEObject* Object = (FEObject*)FEngFindObject(WORLDMAP_PACKAGE, FEOBJECT_EVENT_ID);
	if (Object) FEObject_SetVisibility(Object, Visible);
}

// Hidden until the selected event's ID is filled in, so it doesn't keep the last event's ID while no event is selected
void __fastcall WorldMap_SetInfoGroupData_Hook(void* WorldMap, void*)
{
	SetEventIDVisibility(false);
	hb_WorldMap_SetInfoGroupData.fun(WorldMap);
}

// The event ID of the selected world map event, in WorldMapMain.fng's EVENT_ID
static void __cdecl ShowEventID(const char* EventID)
{
	FEngPrintf(WORLDMAP_PACKAGE, FEOBJECT_EVENT_ID, "%s", EventID ? EventID : "");
	SetEventIDVisibility(true);
}

// 0x560401 (WorldMap::SetInfoGroupData): eax = the event ID, before it makes the TRACK_MAP_<ID> texture name
void __declspec(naked) WorldMap_SetInfoGroupData_EventIDCodeCave()
{
	_asm
	{
		pushad
		push eax
		call ShowEventID
		add esp, 4
		popad

		push eax
		push _aTrackMapS
		push WORLDMAP_SETINFOGROUPDATA_TRACKMAP_EXIT
		ret
	}
}
