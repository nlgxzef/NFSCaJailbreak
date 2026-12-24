#include "stdafx.h"
#include "GTrigger.h"
#include "Interfaces.h"
#include "DebugLog.h"
#include "ArcadeCareer.h"
#include "GCareer.h"
#include "Settings.h"
#include "ScreenPrintf.h"
#include "MinimapIcons.h"
#include "PCFNGs.h"
#include "DrawCar.h"
#include "Game.h"
#include "GRaceParameters.h"
#include "GRaceStatus.h"
#include "GlobalVariables.h"
#include "GvrCheckpointManager.h"
#include "GManager.h"

// 0x63C710 (EWorldMapOnEncounter, the world map's encounter finish lines)
// Temporary diagnostic: encounter races show no finish lines (RANDOM_DESTINATION icons) to choose on the world map.
// Logs the en.proto race, the triggers that point to it with their distance from the player, and the icons made.
void __fastcall GManager_RefreshRandomEncounterIcons_Hook(GManager* Manager, void*, const float* Position)
{
	GRaceParameters* Race = GRaceDatabase_GetRaceFromHash(*(void**)_GRaceDatabase, Attrib_StringHash32("en.proto"));
	DebugLog("Encounter: player %.0f %.0f %.0f, en.proto race %p", Position[0], Position[1], Position[2], Race);

	if (Race)
	{
		Hash RaceKey = Race->mIndex ? Race->mIndex->mKey : Attrib_Instance_GetCollectionKey(Race->mRaceRecord);
		int NumTriggers = 0, NumActivityTriggers = 0;
		GRuntimeInstance* First = *(GRuntimeInstance**)_RuntimeInstances;
		GRuntimeInstance* Instance = First;
		while (Instance)
		{
			if (Instance->mFlags & GRUNTIMEINSTANCE_FLAG_ACTIVITY_TRIGGER)
			{
				NumActivityTriggers++;
				Hash* TargetActivity = (Hash*)Attrib_Instance_GetAttributePointer(&Instance->mGameplay, ATTRIB_TARGETACTIVITY, 0);
				if (TargetActivity && *TargetActivity == RaceKey)
				{
					float* TriggerPosition = ((GTrigger*)Instance)->mWorldTrigger.Position;
					float X = Position[0] - TriggerPosition[0], Y = Position[1] - TriggerPosition[1], Z = Position[2] - TriggerPosition[2];
					if (NumTriggers++ < 40) DebugLog("Encounter: trigger %08X at %.0f %.0f %.0f, %.0f away", Attrib_Instance_GetCollectionKey(&Instance->mGameplay), TriggerPosition[0], TriggerPosition[1], TriggerPosition[2], sqrtf(X * X + Y * Y + Z * Z));
				}
			}
			Instance = Instance->mNext;
			if (Instance == First) break;
		}
		DebugLog("Encounter: race key %08X, %d activity triggers, %d point to en.proto", RaceKey, NumActivityTriggers, NumTriggers);
	}

	hb_GManager_RefreshRandomEncounterIcons.fun(Manager, Position);

	int NumIcons = 0;
	for (unsigned int i = 0; i < Manager->mNumIcons; i++) if (Manager->mIcons[i] && Manager->mIcons[i]->mType == GICON_TYPE_RANDOMENCOUNTER) NumIcons++;
	DebugLog("Encounter: %d finish line icons", NumIcons);
}

// PC 0x648090: event triggers by their career track's availability (or UnlockAllThings), car lots and safehouses by their territory's owner
void GManager_RefreshTriggerAvailability()
{
	GCareer* Career = GetCareer();
	void* RaceDatabase = *(void**)_GRaceDatabase;
	GRuntimeInstance* First = *(GRuntimeInstance**)_RuntimeInstances;
	if (!Career || !RaceDatabase || !First) return;

	GRuntimeInstance* Instance = First;
	do
	{
		GTrigger* Trigger = (GTrigger*)Instance;
		if (Instance->mFlags & GRUNTIMEINSTANCE_FLAG_ENGAGE)
		{
			Hash* RaceKey = (Hash*)Attrib_Instance_GetAttributePointer(&Instance->mGameplay, ATTRIB_TARGETACTIVITY, 0);
			if (RaceKey && *RaceKey)
			{
				GRaceParameters* Race = GRaceDatabase_GetRaceFromKey(RaceDatabase, *RaceKey);
				void* Track = Race ? GCareer_GetTrackByRaceParameter(Career, Race) : nullptr;
				bool Available = Track && (*(BYTE*)_UnlockAllThings == 1 || GCareerTrack_GetIsAvailable(Track));
				if (Available) GTrigger_RefreshIconColor(Trigger);
				GTrigger_SetAvailable(Trigger, Available);
			}
		}
		// Without PCTriggers, 0x2000 is GVR's mark on every special trigger it turned off
		else if (PCTriggers && (Instance->mFlags & (GRUNTIMEINSTANCE_FLAG_CARLOT | GRUNTIMEINSTANCE_FLAG_SAFEHOUSE)))
		{
			GCareerElement* Premises = GCareer_FindPremises(Career, Attrib_Instance_GetCollectionKey(&Instance->mGameplay));
			if (Premises) GTrigger_SetAvailable(Trigger, Premises->mOwner == Career->mPlayerCrew);
		}

		Instance = Instance->mNext;
	} while (Instance && Instance != First);
}

// 0x5FFB21 (GManager::PostStartActivities), 0x5FF459 (race bin set): PC refreshes the triggers first
unsigned int __fastcall GManager_RefreshBinTriggers_Hook(GManager* Manager, void*)
{
	GManager_RefreshTriggerAvailability();
	return GManager_RefreshBinTriggers(Manager);
}

// PC 0x62AF60, called for each marker of the map until it returns false
bool GManager_AddIconForTrackMarker(TrackPositionMarker* Marker, Hash Tag)
{
	if (Marker->NameHash != Tag) return true;

	GIcon* Icon = GManager_AllocIcon(GetGManager(), GICON_TYPE_PURSUITBREAKER, Marker->Position, Marker->Angle * (360.0f / 65536.0f), true);
	if (Icon)
	{
		Icon->mFlags |= GICON_FLAG_ENABLED | GICON_FLAG_SHOWN;
		Icon->mColour = PURSUITBREAKER_ICON_COLOR;
		Icon->mTexHash = bStringHash("MINIMAP_ICON_PURSUIT_BREAKER");
	}
	else DebugLog("PursuitBreakerIcons: no room for an icon, %u icons", GetGManager()->mNumIcons);
	return true;
}

// PC 0x61DCB0, Position is in the simulation's axes
void __fastcall GManager_HidePursuitBreakerIcon(GManager* Manager, void*, const float* Position, float Radius)
{
	if (!Manager) return;
	for (unsigned int i = 0; i < Manager->mNumIcons; i++)
	{
		GIcon* Icon = Manager->mIcons[i];
		if (Icon->mType != GICON_TYPE_PURSUITBREAKER) continue;

		float X = Position[2] - Icon->mPosition[0], Y = -Position[0] - Icon->mPosition[1], Z = Position[1] - Icon->mPosition[2];
		if (X * X + Y * Y + Z * Z <= Radius * Radius) Icon->mFlags &= ~GICON_FLAG_ENABLED;
	}
}
