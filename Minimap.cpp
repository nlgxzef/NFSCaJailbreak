#include "stdafx.h"
#include "MinimapIcons.h"
#include "PCFNGs.h"
#include "DrawCar.h"
#include "Game.h"
#include "GTrigger.h"
#include "ArcadeCareer.h"
#include "GRaceParameters.h"
#include "GRaceStatus.h"
#include "Interfaces.h"
#include "GlobalVariables.h"
#include "GvrCheckpointManager.h"
#include "DebugLog.h"
#include "Settings.h"
#include "WatchCarHUD.h"
#include "CameraAI.h"
#include "FEngHud.h"
#include "IVehicle.h"
#include "IWingman.h"
#include "DALManager.h"
#include "Minimap.h"
#include "WRoadNav.h"

// GVR's checkpoint banners mark the race only when its race logic runs it
static bool UsesGVRBanners()
{
	return !PCRaceLogic || ArcadeCareer::UsesGVRTimer();
}

// PC's Minimap::UpdateGameplayIcons (0x5D90E0): puts the visible GIcons (events, shops, speedtraps...) in the free pool slots after the racers
static void Minimap_UpdateGameplayIcons(Minimap* Map)
{
	FEObject_SetVisibility(Map->mIconFlash, false);

	GManager* Manager = GetGManager();
	if (!Manager) return;

	GIcon* Icons[256];
	int NumIcons = GManager_GatherVisibleIcons(Manager, (void**)Icons, Game_GetFirstPlayer(1)); // Sorted nearest first
	for (int i = 0; i < NumIcons; i++)
	{
		GIcon* Icon = Icons[i];
		if (!Icon->mType || !Icon->mTexHash || !Icon->mColour) continue;
		if (Map->mNumPoolArtUsed >= _countof(Map->mPoolArt)) break;

		FEObject* Art = Map->mPoolArt[Map->mNumPoolArtUsed];
		if (!Art) continue;
		Map->mNumPoolArtUsed++;

		FEObject_SetColorValue(Art, Icon->mColour);
		FEImage_SetTextureHash(Art, Icon->mTexHash);

		// PC keeps the flash only while the GPS routes to the icon; the arcade build has no GPS
		if (Icon->mType != MINIMAP_ICONFLASH_TYPE) Icon->mFlags &= ~GICON_FLAG_FLASH;

		float Position[2] = { Icon->mPosition[0], Icon->mPosition[1] };
		float Direction[2] = { 1.0f, 0.0f };
		Minimap_UpdateElementArt(Map, Position, Direction, Art, (Icon->mFlags & GICON_FLAG_FLASH) != 0, true);
		FEObject_SetRotationZ(Art, 0.0f);
	}
}

// Called at the end of Minimap::Update, where PC places the gameplay icons before hiding the unused pool slots
// PC's Minimap::UpdatePathFinderElements (0x5D9190)
static void Minimap_UpdatePathFinderElements(Minimap* Map, IPlayer* Player)
{
	PathFinderTrail* Trails = (PathFinderTrail*)_Minimap_mPathFinderTrails;

	// PC resets the trail in UpdateRaceRoute when the race route goes away (0x5D2968), GVR's doesn't
	static Hash LastRouteEvent;
	if (Map->mLoadedTrackEventHash != LastRouteEvent)
	{
		LastRouteEvent = Map->mLoadedTrackEventHash;
		Minimap_ResetPathFinderTrails(Map);
	}

	for (int i = 0; i < MINIMAP_NUM_PATHFINDER_TRAILS; i++)
		if (Trails[i].Art) Minimap_UpdateElementArt(Map, Trails[i].Position, Trails[i].Direction, Trails[i].Art, false, true);

	ISimable* Simable = Player ? Player->GetSimable() : nullptr;
	IVehicle* Vehicle = Simable ? (IVehicle*)Simable->Find(IVehicle_IHandle) : nullptr;
	IVehicleAI* AI = Vehicle ? Vehicle->GetAIVehiclePtr() : nullptr;
	IVehicle* WingmanVehicle = AI ? AI->GetWingman() : nullptr;
	IWingman* Wingman = WingmanVehicle ? (IWingman*)WingmanVehicle->Find(IWingman_IHandle) : nullptr;
	if (!Wingman || !Wingman->GetIsWingmanActivated() || Wingman->GetWingmanRole() != ROLE_PATHY) return;

	IVehicleAI* WingmanAI = WingmanVehicle->GetAIVehiclePtr();
	int SideRoute = WingmanAI ? WRoadNav_GetSideRouteShortcutNumber((WRoadNav*)WingmanAI->GetDriveToNav()) : -1;
	GRaceStatus* RaceStatus = GetRaceStatus();
	if (SideRoute == -1 || !RaceStatus) return;
	int Shortcut = GRaceStatus_GetSideRouteShortcutNumber(RaceStatus, (short)SideRoute);
	if (Shortcut == GRACESTATUS_NO_SHORTCUT || RaceStatus->mShortcutsExittedByActivatedPathy[Shortcut]) return;

	float Position[2], Direction[2];
	GetVehicleVectors(Position, Direction, WingmanVehicle->GetSimable());
	PathFinderTrail& Head = Trails[Map->mPathFinderHeadTrail % MINIMAP_NUM_PATHFINDER_TRAILS];
	float dx = Head.Position[0] - Position[0], dy = Head.Position[1] - Position[1];
	if (sqrtf(dx * dx + dy * dy) < MINIMAP_PATHFINDER_TRAIL_SPACING) return;

	Map->mPathFinderHeadTrail = (Map->mPathFinderHeadTrail + 1) % MINIMAP_NUM_PATHFINDER_TRAILS;
	PathFinderTrail& New = Trails[Map->mPathFinderHeadTrail];
	New.Position[0] = Position[0];
	New.Position[1] = Position[1];
	New.Direction[0] = Direction[0];
	New.Direction[1] = Direction[1];
	if (New.Art) Minimap_UpdateElementArt(Map, New.Position, New.Direction, New.Art, false, true);
}

// The Minimap ctor's 30 MINIMAP_ICON_WINGMAN_TRAIL clones of PLAYERCARINDICATOR (PC 0x5E4FF0), made like the arcade ctor's pool clones
Minimap* __fastcall Minimap_Minimap_Hook(Minimap* Map, void*, const char* PackageName, int Unknown)
{
	hb_Minimap_Minimap.fun(Map, PackageName, Unknown);
	PathFinderTrail* Trails = (PathFinderTrail*)_Minimap_mPathFinderTrails;
	FEGroup* Group = (FEGroup*)Map->mRaceIconsGroup;
	FEObject* Source = (FEObject*)FEngFindObject(Map->pPackageName, FEHashUpper("PLAYERCARINDICATOR"));
	Hash Texture = bStringHash(MINIMAP_PATHFINDER_TRAIL_TEXTURE);
	for (int i = 0; i < MINIMAP_NUM_PATHFINDER_TRAILS; i++)
	{
		FEObject* Clone = (Source && Group) ? (*(FEObject*(__thiscall**)(FEObject*, bool))(*(DWORD*)Source + FEOBJECT_VTABLE_CLONE * 4))(Source, false) : nullptr;
		Trails[i].Art = Clone;
		if (!Clone) continue;
		FEImage_SetTextureHash(Clone, Texture);
		FEObject_SetColorValue(Clone, MINIMAP_PATHFINDER_TRAIL_COLOR);
		Clone->pData->Pos.z += MINIMAP_POOL_ART_DEPTH;
		FEMinList_AddNode(&Group->Children, Group->Children.tail, Clone);
		FEObject_SetVisibility(Clone, false);
		HudElement_AddObject(Map->Objects, Clone);
	}
	Minimap_ResetPathFinderTrails(Map); // Far away until the scout drops one
	return Map;
}

void __fastcall Minimap_ClearRemainingArt_Hook(Minimap* Map, void*)
{
	if (MinimapIcons) Minimap_UpdateGameplayIcons(Map);
	if (ScoutTrail) Minimap_UpdatePathFinderElements(Map, (IPlayer*)Game_GetFirstPlayer(1));
	Minimap_ClearRemainingArt(Map);
}

// GVR colors the start/finish banner's icon green until the last lap, then red (0x585480). The package's icon is red already.
static void Minimap_UpdateFinishLineColor(FEObject* FinishLine, GRaceParameters* Race)
{
	static FEObject* ColoredObject = nullptr;
	static FEColor PackageColor;
	FEObjData* Data = FinishLine->pData;
	if (!Data) return;
	if (ColoredObject != FinishLine)
	{
		ColoredObject = FinishLine;
		if (Data->Col.g != 255 || Data->Col.r) PackageColor = Data->Col; // Not our green: a new HUD's icon can reuse the address
	}

	void* DAL = (void*)_gTheDALManager;
	int NumLaps = 0, LapsDone = 0;
	DALManager_GetInt(DAL, DAL_EVENT_NUM_LAPS, &NumLaps, -1, -1, -1);
	IPlayer* Player = (IPlayer*)Game_GetFirstPlayer(1);
	if (Player) DALManager_GetInt(DAL, DAL_RACER_LAPS_COMPLETED, &LapsDone, Player->GetSettingsIndex(), -1, -1);

	// Only circuits have laps left: speedtrap and other point to point races can have a lap count too
	bool LastLap = !GRaceParameters_GetIsLoopingRace(Race) || LapsDone + 1 >= NumLaps;
	FEObject_SetColorValue(FinishLine, LastLap ? 0xFF000000 | PackageColor.r << 16 | PackageColor.g << 8 | PackageColor.b : MINIMAP_FINISHLINE_COLOR_LAPS_LEFT);
}

// 0x58AF44: PC's finish line icon. The start line too in circuits, PC has no icon for a sprint's start.
void __fastcall Minimap_UpdateRaceElements_Hook(Minimap* Map, void*)
{
	if (UsesGVRBanners())
	{
		Minimap_UpdateRaceElements(Map);
		return;
	}

	// GVR's clones aren't used here, so the first slot holds the package's own image like PC's mRaceRouteFinishLine
	FEObject*& FinishLine = Map->mFinishLineArt[0];
	if (!FinishLine)
	{
		FinishLine = (FEObject*)FEngFindObject(Map->pPackageName, FEHashUpper("MINIMAP_ICON_FINISHLINE"));
		if (FinishLine) HudElement_RegisterObject(Map->Objects, FinishLine);
	}

	if (FinishLine)
	{
		// PC sets the position when it loads the route
		static Hash FinishEventHash = 0;
		static float FinishPosition[3], FinishDirection[3];

		GRaceParameters* Race = nullptr;
		if (Map->mRenderRaceRoute && Map->mLoadedTrackEventHash)
		{
			Race = GRaceDatabase_GetRaceFromHash(*(void**)_GRaceDatabase, Map->mLoadedTrackEventHash);
			if (Race && FinishEventHash != Map->mLoadedTrackEventHash)
			{
				FinishEventHash = Map->mLoadedTrackEventHash;
				GRaceParameters_GetFinishPosition(Race, FinishPosition);
				GRaceParameters_GetFinishDirection(Race, FinishDirection);
				DebugLog("Minimap: finish line of %08X at %.0f %.0f", FinishEventHash, FinishPosition[2], -FinishPosition[0]);
			}
		}

		if (Race)
		{
			float Position[2] = { FinishPosition[2], -FinishPosition[0] };
			float Direction[2] = { FinishDirection[2], -FinishDirection[0] };
			if (MinimapFinishLineLapColor) Minimap_UpdateFinishLineColor(FinishLine, Race); // Before UpdateElementArt, which sets the alpha
			Minimap_UpdateElementArt(Map, Position, Direction, FinishLine, false, true);
		}
		else
		{
			FinishEventHash = 0;
			FEObject_SetVisibility(FinishLine, false);
		}
	}

	Minimap_UpdateMiniMapItems(Map);
}

// 0x585AA7: GVR takes 1 off the number of banners in races that don't loop, so no banners became -1, capped at 12 icons that were never placed
int Minimap_GetNumGVRBanners_Hook()
{
	int NumBanners = UsesGVRBanners() ? GvrCheckpoints_GetNumBanners() : 0;
	return NumBanners > 0 || *(bool*)_GvrIsLoopingRace ? NumBanners : 1;
}

// 0x58D952 (FEngHud::Update)
void __fastcall Minimap_Update_Hook(Minimap* Map, void*, IPlayer* Player, float Scale, float DeltaTime)
{
	WatchedCarScope Scope(Player, false);
	hb_Minimap_Update.fun(Map, Player, Scale, DeltaTime);
}

// 0x58AF2E (Minimap::Update): the watched car is the minimap's arrow, so the player's car takes its place among the opponents
void __fastcall Minimap_UpdateAiRacerElements_Hook(Minimap* Map, void*, eVehicleList List, IVehicle* Vehicle)
{
	VehicleList& Racers = GetVehicleList(List);
	VehicleList& Players = GetVehicleList(VEHICLE_PLAYERS);
	if (!HUDSimable || !Players.Count || Racers.Count > _countof(Racers.Storage))
	{
		hb_Minimap_UpdateAiRacerElements.fun(Map, List, Vehicle);
		return;
	}

	IVehicle* Shown[_countof(Racers.Storage) + 1];
	unsigned int NumShown = 0;
	Shown[NumShown++] = Players.Vehicles[0];
	for (unsigned int i = 0; i < Racers.Count; i++)
		if (Racers.Vehicles[i] != Vehicle) Shown[NumShown++] = Racers.Vehicles[i];

	IVehicle** Vehicles = Racers.Vehicles;
	unsigned int Count = Racers.Count;
	Racers.Vehicles = Shown;
	Racers.Count = NumShown;
	hb_Minimap_UpdateAiRacerElements.fun(Map, List, Vehicle);
	Racers.Vehicles = Vehicles;
	Racers.Count = Count;
}
