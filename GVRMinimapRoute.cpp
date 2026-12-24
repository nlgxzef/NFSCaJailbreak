#include "stdafx.h"
#include "GVRMinimapRoute.h"
#include "FELayout.h"
#include "FEngHud.h"
#include "WidescreenHUD.h"
#include "PCFNGs.h"
#include "Settings.h"

float GVRMinimapRouteMoveX; // FE units the widescreen HUD moved the minimap group
static bool GVRMinimapRoutePCHUD; // This frame's route is on the PC HUD
static float GVRMinimapRoutePCCentreX, GVRMinimapRoutePCCentreY; // PC HUD: the backing's package position, where the mask rectangle goes

// 0x558BAA (cFEngRender::RenderObject, GVR minimap route; this = GVR's Minimap, 0xA0B634)
// The map position and scale are set for every frame here, from the HUD on screen: the game reads them once a launch (see _GVRMinimapScaleX).
// The PC HUD has no ZGVR_MAP: FEngFindObject gives a hidden stand-in near 0,0, which put the route at the top left.
// There the route goes like PC's (Minimap::RenderCallback 0x5D2990): on the minimap backing's place in the package, unscaled, with the mask rectangle centred on it
// (GVRMinimapRoute_SetRect_Hook). GVR's route position is 320 + mOuterGroupScale * mTrackMapCentre + the map X global, and on the PC HUD mTrackMapCentre is
// already the backing's place (PC's route goes by it alone), so the global only makes up the difference: with the backing's place in it too, the route went twice as far left.

static bool GetMinimapBackingPosition(FEPackage* Package, Minimap* Map, float* X, float* Y)
{
	return Package && Map && Map->mBacking && GetFEObjectPackagePosition(Package->Objects, Map->mBacking, X, Y);
}

int __fastcall GVRMinimapRoute_Render_Hook(void* MinimapObject, void*, void* Object)
{
	Minimap* Map = (Minimap*)MinimapObject;
	FEPackage* Package = (FEPackage*)FEngFindPackage("HUD_SingleRace.fng");
	bool PCPackage = Package && PCFNGs_IsPCPackage(Package);

	GVRMinimapRouteMoveX = 0.0f;
	GVRMinimapRoutePCHUD = false;
	FEObject* MapGroup = PCPackage ? nullptr : (FEObject*)FEngFindObject("HUD_SingleRace.fng", GVR_HUD_MINIMAP_GROUP);
	if (MapGroup)
	{
		FEVector3& Pos = MapGroup->pData->Pos;
		GVRMinimapRouteMoveX = -AppliedGVRWidescreenMove; // MoveGVRWidescreenHUDGroups, the minimap group goes left
		*(float*)_GVRMinimapX = Pos.x - GVRMinimapRouteMoveX + 12.0f; // Same as GVR's 800x600 cabinet path, on the group's own place
		*(float*)_GVRMinimapY = Pos.y + 70.0f;
		*(float*)_GVRMinimapScaleX = MapGroup->pData->Size.x; // FE::Object::GetScaleX of a group
		*(float*)_GVRMinimapScaleY = MapGroup->pData->Size.y;
	}
	else if (PCPackage && Map)
	{
		float BackingX, BackingY;
		if (GetMinimapBackingPosition(Package, Map, &BackingX, &BackingY))
		{
			GVRMinimapRoutePCHUD = true;
			GVRMinimapRoutePCCentreX = BackingX;
			GVRMinimapRoutePCCentreY = BackingY;
			*(float*)_GVRMinimapX = BackingX - Map->mOuterGroupScale * Map->mTrackMapCentre.x;
			*(float*)_GVRMinimapY = BackingY - Map->mOuterGroupScale * Map->mTrackMapCentre.y;
			*(float*)_GVRMinimapScaleX = 1.0f;
			*(float*)_GVRMinimapScaleY = 1.0f;
		}
	}

	return hb_GVRMinimapRoute_Render.fun(MinimapObject, Object);
}

// 0x5772FB (GVR minimap route, mask rectangle in FE units)
void __fastcall GVRMinimapRoute_SetRect_Hook(void* Renderer, void*, float* Min, float* Max)
{
	if (Min && Max)
	{
		Min[0] += GVRMinimapRouteMoveX;
		Max[0] += GVRMinimapRouteMoveX;
		if (GVRMinimapRoutePCHUD) // Centred on the backing like PC, not on GVR's ring (GVR's mask offset, mTrackMapCentre and the map X global)
		{
			float OffsetX = GVRMinimapRoutePCCentreX + FE_WIDTH / 2 - (Min[0] + Max[0]) / 2;
			float OffsetY = GVRMinimapRoutePCCentreY + FE_HEIGHT / 2 - (Min[1] + Max[1]) / 2;
			Min[0] += OffsetX;
			Max[0] += OffsetX;
			Min[1] += OffsetY;
			Max[1] += OffsetY;
		}

		FELayout Layout;
		if (GetFELayout(&Layout))
		{
			ApplyFELayoutToPoint(&Min[0], &Min[1], Layout);
			ApplyFELayoutToPoint(&Max[0], &Max[1], Layout);
		}
	}
	hb_GVRMinimapRoute_SetRect.fun(Renderer, Min, Max);
}

// 0x5773FE (GVR minimap route, route to FE units matrix, row vectors; the route is drawn with it too)
int __fastcall GVRMinimapRoute_SetMatrix_Hook(void* Renderer, void*, void* Texture, float* Matrix)
{
	if (Matrix)
	{
		FELayout Layout;
		if (!GetFELayout(&Layout)) Layout = { 1.0f, 1.0f, 0.0f, 0.0f };

		float TranslateX = FE_WIDTH / 2 - FE_WIDTH / 2 * Layout.ScaleX + Layout.OffsetX + GVRMinimapRouteMoveX * Layout.ScaleX;
		float TranslateY = FE_HEIGHT / 2 - FE_HEIGHT / 2 * Layout.ScaleY + Layout.OffsetY;
		for (int Row = 0; Row < 4; Row++)
		{
			float* M = Matrix + Row * 4;
			M[0] = M[0] * Layout.ScaleX + M[3] * TranslateX;
			M[1] = M[1] * Layout.ScaleY + M[3] * TranslateY;
		}
	}
	return hb_GVRMinimapRoute_SetMatrix.fun(Renderer, Texture, Matrix);
}
