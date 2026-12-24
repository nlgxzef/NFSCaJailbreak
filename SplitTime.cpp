#include "stdafx.h"
#include "DALIDs.h"
#include "FEngHud.h"
#include "DebugLog.h"
#include "Settings.h"
#include "VideoSettings.h"
#include "WidescreenHUD.h"
#include "PCFNGs.h"
#include "ArcadeCareer.h"
#include "GlobalVariables.h"
#include "CameraMover.h"
#include "eViewPlatInfo.h"
#include "DALManager.h"
#include "SplitTime.h"

void __fastcall SplitTime_Update(SplitTime* Element, void*, IPlayer* Player)
{
	if (!Element || !Player) return; // PC's update runs only with a player too
	void* DAL = (void*)_gTheDALManager;
	int EventType = 0;
	DALManager_GetInt(DAL, DAL_EVENT_TYPE, &EventType, -1, -1, -1);
	if (EventType == 12) return;
	bool Drift = EventType == 5 || EventType == 6;

	int PlayerIndex = Player->GetSettingsIndex();
	int LapsDone = 0;
	DALManager_GetInt(DAL, DAL_RACER_LAPS_COMPLETED, &LapsDone, PlayerIndex, -1, -1);

	if (DebugLogEnabled) // TEMPORARY: why the split times don't flash
	{
		static SplitTime* LoggedElement = nullptr;
		static int LoggedLaps = -2, LoggedSplit = -2, LoggedHasNext = -1;
		float Next = 0.0f;
		int HasNext = DALManager_GetFloat(DAL, DAL_RACER_SPLIT_TIME, &Next, PlayerIndex, Element->mLastSplit + 1, -1) ? 1 : 0;
		if (Element != LoggedElement || LapsDone != LoggedLaps || Element->mLastSplit != LoggedSplit || HasNext != LoggedHasNext)
		{
			LoggedElement = Element;
			LoggedLaps = LapsDone;
			LoggedSplit = Element->mLastSplit;
			LoggedHasNext = HasNext;
			int NumLaps = 0;
			DALManager_GetInt(DAL, DAL_EVENT_NUM_LAPS, &NumLaps, -1, -1, -1);
			DebugLog("SplitTime: update, event type %d, laps done %d of %d, last lap %d, last split %d, split %d %s (%.2f)", EventType, LapsDone, NumLaps,
				Element->mLastLap, Element->mLastSplit, Element->mLastSplit + 1, HasNext ? "ready" : "not ready", Next);
		}
	}

	Hash Label = 0, Color = 0, Icon = 0;
	float Time = 0.0f;
	int Score = 0;
	if (Element->mLastLap >= LapsDone)
	{
		// Next split on this lap
		if (Drift)
		{
			if (!DALManager_GetInt(DAL, DAL_RACER_DRIFT_SPLIT_SCORE, &Score, PlayerIndex, Element->mLastSplit + 1, Element->mLastLap)) return;
			Label = 0x65907426;
			Color = Score < 0 ? 0x5230FAF6 : 0x9847B3E3;
		}
		else
		{
			if (!DALManager_GetFloat(DAL, DAL_RACER_SPLIT_TIME, &Time, PlayerIndex, Element->mLastSplit + 1, -1)) return;
			Label = 0x7771A159;
			Color = Time < 0.0f ? 0x5230FAF6 : 0x9847B3E3;
			Icon = bStringHash("FLASHER_ICON_SPLITTIME");
		}
		Element->mLastSplit++;
	}
	else
	{
		// New lap: the last lap's time
		if (Drift) Element->mLastSplit = -1;
		else
		{
			int NumLaps = 0;
			DALManager_GetInt(DAL, DAL_EVENT_NUM_LAPS, &NumLaps, -1, -1, -1);
			if (LapsDone != NumLaps)
			{
				DALManager_GetFloat(DAL, DAL_RACER_LAP_TIME, &Time, PlayerIndex, Element->mLastLap, -1);
				Label = 0x7A6F9F0A;
				Color = 0x8AB83EDB;
				Icon = bStringHash("TIMER_ICON");
			}
		}
		Element->mLastLap = LapsDone;
		if (!Label) return;
	}

	char Value[16];
	if (Drift) snprintf(Value, sizeof(Value), "%d", Score);
	else
	{
		int Ticks = (int)(Time * 4000.0f + 0.5f); // Timer: 4000 ticks a second
		Timer_PrintToHUDString(&Ticks, Value, 4);
	}
	char Text[64];
	snprintf(Text, sizeof(Text), "%s\n%s", GetLocalizedString(Label), Value);
	if (DebugLogEnabled) DebugLog("SplitTime: flasher \"%s\" icon %08X color %08X", Text, Icon, Color); // TEMPORARY
	if (void* Event = EventSys_Event_Allocate(36, 0))
		EFlasherGeneric_EFlasherGeneric(Event, PlayerIndex, Text, Icon, Color, 1, 1, 1);
}
