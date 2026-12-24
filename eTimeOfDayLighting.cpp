#include "stdafx.h"
#include "DALIDs.h"
#include "VideoSettings.h"
#include "DebugLog.h"
#include "GlobalVariables.h"
#include "UserProfile.h"
#include "Settings.h"
#include "FEOptionsStateManager.h"
#include "eTimeOfDayLighting.h"

static bool TimeOfDayBrightnessChanged;

static void SetTimeOfDayBrightness(float Light)
{
	*(float*)_MainViewBrightness = GameBrightness.MainView * Light;
	*(float*)_CarEnvMapBrightness = GameBrightness.CarEnvMap * Light;
	*(float*)_RoadReflectionBrightness = GameBrightness.RoadReflection * Light;
	*(float*)_CarSHBrightness = GameBrightness.CarSH * Light;
	*(float*)_CarEnvMapSceneryBrightness = GameBrightness.CarEnvMapScenery * Light;
	for (DWORD Immediate : WorldBrightnessImmediates) *(float*)Immediate = Light; // The game's 1.0
}

static int LastGameFlowState;

// After eTimeOfDayLighting::UpdateTime
static void UpdateTimeOfDayLighting(eTimeOfDayLighting* TOD)
{
	if (GetTimeOfDayLightingInWorld())
	{
		SetTimeOfDayBrightness(GetTimeOfDayCurve(TOD->CurrentTimeOfDay, TimeOfDayValues.LightMin, TimeOfDayValues.LightMax));
		TimeOfDayBrightnessChanged = true;
	}
	else if (TimeOfDayBrightnessChanged)
	{
		SetTimeOfDayBrightness(1.0f); // The front end keeps the game's
		TimeOfDayBrightnessChanged = false;
	}
}

// Every world load: free roam, or a race whose setup didn't choose a time
static void CheckRandomTimeOfDay()
{
	int State = *(int*)_GameFlowManagerState;
	if (State == GAMEFLOW_STATE_RACING && LastGameFlowState != GAMEFLOW_STATE_RACING)
	{
		if (!TimeOfDayPickedForLoad) SetRandomTimeOfDay("world loaded");
		TimeOfDayPickedForLoad = false;
	}
	LastGameFlowState = State;
}

// Render setup, every frame, the front end too
void __fastcall eTimeOfDayLighting_UpdateTime_Hook(eTimeOfDayLighting* TOD, void*)
{
	if (RandomTimeOfDay) CheckRandomTimeOfDay();
	if (TimeOfDayPreview) UpdateTimeOfDayPreview();

	// [Display] StopTimeOfDayWhenPaused: the clock runs on real time (eTimeOfDayLighting::UpdateTime), so it would keep going in the pause menu
	bool Paused = StopTimeOfDayWhenPaused && DALPauseStates_ShouldPause();
	float Time = TOD->CurrentTimeOfDay;
	int Direction = TOD->UpdateDirection;
	((void(__thiscall*)(eTimeOfDayLighting*))ETIMEOFDAYLIGHTING_UPDATETIME)(TOD);

	// [TimeOfDay] FEMin/FEMax, WorldMin/WorldMax: UpdateTime's limits are patched to 0 (0 - 1), the clock turns back at these instead.
	// The sun was placed from the time before this, at most one frame's move away.
	if (!OnlineManager_IsOnlineRace((void*)_TheOnlineManager))
	{
		bool FrontEnd = *(int*)_GameFlowManagerState == GAMEFLOW_STATE_IN_FRONTEND;
		float Min = FrontEnd ? TimeOfDayValues.FEMin : TimeOfDayValues.WorldMin;
		float Max = FrontEnd ? TimeOfDayValues.FEMax : TimeOfDayValues.WorldMax;
		if (TOD->CurrentTimeOfDay < Min || TOD->CurrentTimeOfDay > Max)
		{
			TOD->CurrentTimeOfDay = std::clamp(TOD->CurrentTimeOfDay, Min, Max);
			TOD->UpdateDirection = TOD->CurrentTimeOfDay == Min ? 1 : -1; // Away from the limit, as the game turns it back
		}
	}
	if (Paused)
	{
		TOD->CurrentTimeOfDay = Time;
		TOD->UpdateDirection = Direction;
	}

	if (TimeOfDayLighting) UpdateTimeOfDayLighting(TOD);
}
