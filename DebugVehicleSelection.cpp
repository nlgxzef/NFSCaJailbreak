#include "stdafx.h"
#include "ScreenPrintf.h"
#include "Settings.h"
#include "GlobalVariables.h"
#include "WidescreenHUD.h"
#include "Interfaces.h"
#include "GRaceStatus.h"
#include "DebugLog.h"
#include "Attrib.h"
#include "CameraMover.h"
#include "IVehicle.h"
#include "DebugVehicleSelection.h"

// SimSurface's CollectionName
const char* GetSurfaceName(AttribInstance& Surface)
{
	if (!Surface.Collection) return nullptr;
	const char* Name = *(const char**)(Surface.LayoutPtr + SIMSURFACE_COLLECTION_NAME);
	return Name && !IsBadStringPtrA(Name, 64) ? Name : nullptr;
}

char CollisionSurface[64]; // DebugVehicleSelection::mCollisionSurface

// --- Vehicle, surface and collision (ProStreet DebugVehicleSelection::DebugDisplay and ReportCollision) ---
// PS3 Carbon keeps DebugDisplay without its prints and never calls ReportCollision; LocalPlayer::OnCollision still looks up
// the other object of a collision without using it, so the collision is reported from there.
char CollisionObject[64]; // DebugVehicleSelection::mCollisionObject

// DebugVehicleSelection::DebugDisplay (ProStreet, PrintVehicleSurface): the player's car, the surface under it (and a puddle on it) and the last collision
void DebugVehicleSelection_DebugDisplay()
{
	if (!GetNumPlayers() || !GetPlayer(0)) return;
	ISimable* Simable = GetPlayer(0)->GetSimable();
	IVehicle* Vehicle = Simable ? (IVehicle*)Simable->Find(IVehicle_IHandle) : nullptr;
	if (!Vehicle) return;

	const char* VehicleName = Vehicle->GetVehicleName();
	if (VehicleName) ScreenShadowPrintf(-300, 220, "Vehicle: %s", VehicleName);

	WWorldPos* WPos = Simable->GetWPos();
	AttribInstance Surface(WPos ? WPos->fSurface : nullptr); // SimSurface
	const char* Puddle = "";
	if (DynamicSurface_Query(Simable->GetPosition(), &Surface)) Puddle = "(puddle)";
	const char* SurfaceName = GetSurfaceName(Surface);
	ScreenShadowPrintf(-100, 220, "Surface: %s %s", SurfaceName ? SurfaceName : "", Puddle);
	ScreenShadowPrintfNoWidescreenMove(50, 220, "Collision: %s --- %s", CollisionObject, CollisionSurface);
}
