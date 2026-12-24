#include "stdafx.h"
#include "GRaceParameters.h"
#include "DALIDs.h"
#include "VideoSettings.h"
#include "DebugLog.h"
#include "GlobalVariables.h"
#include "UserProfile.h"
#include "Settings.h"
#include "FEOptionsStateManager.h"
#include "ScreenPrintf.h"
#include "eTimeOfDayLighting.h"

// GRaceParameters::GetNumLaps and GetIsLoopingRace, PC versions (GVR replaced them with the GVR checkpoint data globals)
int GRaceParameters_GetNumLaps(GRaceParameters* RaceParameters)
{
	if (RaceParameters->mIndex) return RaceParameters->mIndex->mNumLaps;

	int* NumLaps = (int*)RaceParameters->mRaceRecord->GetPtr(247316837); // NumLaps
	if (!NumLaps) NumLaps = (int*)Attrib_DefaultDataArea(4);
	return *NumLaps;
}

bool GRaceParameters_GetIsLoopingRace(GRaceParameters* RaceParameters)
{
	if (RaceParameters->mIndex) return (RaceParameters->mIndex->mFlags & GRACEINDEX_FLAG_LOOPING) != 0;

	BYTE* IsLoopingRace = (BYTE*)RaceParameters->mRaceRecord->GetPtr(1788505947); // IsLoopingRace
	if (!IsLoopingRace) IsLoopingRace = (BYTE*)Attrib_DefaultDataArea(1);
	return *IsLoopingRace != 0;
}

// 0x5FBEFA, 0x5FC062 (GRaceParameters::GenerateIndex, number of laps and looping race flag)
// GVR stores its checkpoint data globals (1 lap, not looping) in the race index, so races copied to a GRaceCustom (crew tutorial etc.) become one-lap sprints
// and racers stay at 100% race complete after the first lap (wingmen can't tell who is ahead). Use the race parameters like PC.
void __declspec(naked) GRaceParameters_GenerateIndex_NumLapsCodeCave()
{
	_asm
	{
		push ecx
		push edx
		push edi // GRaceParameters
		call GRaceParameters_GetNumLaps
		add esp, 4
		pop edx
		pop ecx
		retn
	}
}

void __declspec(naked) GRaceParameters_GenerateIndex_IsLoopingRaceCodeCave()
{
	_asm
	{
		push ecx
		push eax
		push edi // GRaceParameters
		call GRaceParameters_GetIsLoopingRace
		add esp, 4
		mov dl, al
		pop eax
		pop ecx
		retn
	}
}

void __fastcall GRaceParameters_SetupTimeOfDay_Hook(void* RaceParameters, void*)
{
	TimeOfDaySetByRace = false;
	((void(__thiscall*)(void*))SETUPTIMEOFDAY)(RaceParameters);
	if (!TimeOfDaySetByRace) SetRandomTimeOfDay("race without a time");
	else DebugLog("Time of day: race's own %.2f", (*(eTimeOfDayLighting**)_eTimeOfDayLighting)->CurrentTimeOfDay);
	SetTimeOfDayPicked();
}

// 0x61A033, 0x61A181, 0x61A277 (Game_InitRacers)
void* __fastcall GRaceParameters_GetOpponentChar_Hook(GRaceParameters* RaceParameters, void*, unsigned int Index)
{
	if (Index > 0 && RaceParameters->mRaceRecord && !Attrib_Instance_GetAttributePointer(RaceParameters->mRaceRecord, GRACEPARAMETERS_OPPONENTS_KEY, Index))
	{
		unsigned int Count = 0;
		while (Count < GRACEPARAMETERS_MAX_OPPONENTS && Attrib_Instance_GetAttributePointer(RaceParameters->mRaceRecord, GRACEPARAMETERS_OPPONENTS_KEY, Count)) Count++;
		if (Count) Index %= Count;
	}
	return GRaceParameters_GetOpponentChar(RaceParameters, Index);
}
