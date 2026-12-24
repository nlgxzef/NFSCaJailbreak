#include "stdafx.h"
#include "WidescreenHUD.h"
#include "FEObject.h"
#include "Settings.h"
#include "PCFNGs.h"

std::map<float*, WidescreenHUDKey> WidescreenHUDKeys;

// The scripts move HUD objects for 16:9. On a 4:3 layout centered on the screen, the side of the screen is 240 * aspect - 320 units away from the 4:3 side.
// [Graphics] HudAspectRatioConstraint: Auto, a ratio (16:9) or a resolution (1920x1080), 0 for Auto
float ParseHudAspectRatioConstraint(std::string Value)
{
	size_t Comment = Value.find("//");
	if (Comment != std::string::npos) Value.erase(Comment);

	float A = 0.0f, B = 0.0f;
	char Separator = 0;
	if (sscanf_s(Value.c_str(), " %f %c %f", &A, &Separator, 1, &B) == 3 && (Separator == ':' || Separator == 'x' || Separator == 'X') && A > 0.0f && B > 0.0f) return A / B;
	return 0.0f;
}

// Aspect ratio of the area the HUD uses
float GetHUDAspectRatio()
{
	int Width = *(int*)_BackBufferWidth;
	int Height = *(int*)_BackBufferHeight;
	if (Width <= 0 || Height <= 0) return 16.0f / 9.0f;

	float Aspect = (float)Width / (float)Height;
	if (HudAspectRatioConstraint > 0.0f) return HudAspectRatioConstraint < Aspect ? HudAspectRatioConstraint : Aspect;
	if (Aspect >= TRIPLE_SCREEN_MIN_ASPECT) return Aspect / 3.0f; // The middle screen
	return Aspect;
}

// Multiplier for the widescreen scripts' 120 units: the HUD sides go to the screen sides, 320 * (aspect / (4 / 3)) - 320 units away from the 4:3 sides
float GetWidescreenHUDScale()
{
	float Scale = (320.0f * GetHUDAspectRatio() / (4.0f / 3.0f) - 320.0f) / HUD_WIDESCREEN_MOVE;
	return Scale > 0.0f ? Scale : 0.0f;
}

void ScaleWidescreenHUDKey(float* X, float Scale)
{
	// Packages are loaded again often and memory gets reused, remember what was written to tell a scaled key from a new one
	auto Key = WidescreenHUDKeys.find(X);
	if (Key == WidescreenHUDKeys.end() || Key->second.Written != *X) Key = WidescreenHUDKeys.insert_or_assign(X, WidescreenHUDKey{ *X, *X }).first;

	*X = Key->second.Original * Scale;
	Key->second.Written = *X;
}

// Like ScaleWidescreenHUDKey for an absolute position: scale its distance from Origin
void ScaleWidescreenHUDBaseKey(float* X, float Origin, float Scale)
{
	auto Key = WidescreenHUDKeys.find(X);
	if (Key == WidescreenHUDKeys.end() || Key->second.Written != *X) Key = WidescreenHUDKeys.insert_or_assign(X, WidescreenHUDKey{ *X, *X }).first;

	*X = Origin + (Key->second.Original - Origin) * Scale;
	Key->second.Written = *X;
}

void ScaleWidescreenHUDScript(FEObject* Object, Hash ScriptHash, float Scale)
{
	float InitX;
	bool HasInitX = GetFEObjectInitX(Object, &InitX);

	FELIST_FOR(Object->Scripts, FEScript, Script)
	{
		if (Script->ID != ScriptHash) continue;

		FEKeyTrack* Track = FindFEScriptPositionTrack(Script);
		if (Track)
		{
			// LEFT_GROUP_MOVER and RIGHT_GROUP_MOVER set an absolute position (INIT X -/+ 120) with no delta keys
			if (HasInitX) ScaleWidescreenHUDBaseKey(&Track->BaseKey.Val[0], InitX, Scale);

			FERefList* DeltaKeys = Track->DeltaKeys.Get();
			if (DeltaKeys) FELIST_FOR(*DeltaKeys, FEKeyNode, Key) ScaleWidescreenHUDKey(&Key->Val[0], Scale);
		}
	}
}

// Message responses run scripts on their target (Param is the script hash)
void ScaleWidescreenHUDResponses(FEPackage* Package, FEMinList& Responses, FEObject* Owner, Hash Message, float Scale)
{
	FELIST_FOR(Responses, FEMessageResponse, MessageResponse)
	{
		if (MessageResponse->MsgID != Message) continue;

		FEResponse* Response = MessageResponse->pResponseList;
		for (unsigned int i = 0; Response && i < MessageResponse->Count; i++, Response++)
		{
			FEObject* Object = FindFEObjectByGUID(Package->Objects, Response->ResponseTarget);
			if (!Object) Object = Owner;
			if (Object) ScaleWidescreenHUDScript(Object, Response->ResponseParam, Scale);
		}
	}
}

void ScaleWidescreenHUDObjects(FEPackage* Package, FEMinList& List, Hash Message, float Scale)
{
	FELIST_FOR(List, FEObject, Object)
	{
		ScaleWidescreenHUDResponses(Package, Object->Responses, Object, Message, Scale);
		if (Object->Type == FE_Group) ScaleWidescreenHUDObjects(Package, ((FEGroup*)Object)->Children, Message, Scale);
	}
}

// Scale the X position delta keys of the scripts the widescreen message runs, so the HUD reaches the sides of the screen on any aspect ratio.
void ScaleWidescreenHUDPackage(FEPackage* Package, Hash Message)
{
	if (!Package) return;

	float Scale = GetWidescreenHUDScale();
	ScaleWidescreenHUDResponses(Package, Package->Responses, NULL, Message, Scale);
	ScaleWidescreenHUDObjects(Package, Package->Objects, Message, Scale);
}

// 0x55E4FE, 0x55E54A (HUD popup message, cFEng::QueuePackageMessage for every package)
// It sends the widescreen message to every package again when it shows.
void __fastcall HudPopup_QueuePackageMessage_Hook(void* cFEng, void*, Hash Message, void* Object, FEPackage* Package, int Arg4, int Arg5)
{
	ScaleWidescreenHUDPackage(Package, Message);
	hb_HudPopup_QueuePackageMessage.fun(cFEng, Message, Object, Package, Arg4, Arg5);
}

GVRWidescreenHUDGroup GVRWidescreenHUDGroups[] =
{
	{ GVR_HUD_MINIMAP_GROUP, -1.0f },
	{ 0xB7A3BC7A, -1.0f }, // TIME_GROUP
	{ 0x7D74D484, -1.0f }, // DRIFT_GROUP
	{ 0x146510ED, -1.0f }, // PLYRS_DRIFT_POINTS
	{ 0x89CCDEF2, -1.0f }, // TA_SPLITS
	{ 0xAB8A0643, 1.0f }, // MAIN_TAC_GAUGE
};

// Returns whether the package has GVR's minimap group (the minimap icons are in it, they move with it)
bool MoveGVRWidescreenHUDGroups(FEPackage* Package, float Amount)
{
	if (!Package) return false;
	if (PCFNGs_IsPCPackage(Package)) return false; // The PC HUD's widescreen scripts move all of it (its MAIN_TAC_GAUGE too)

	bool HasMinimapGroup = false;
	for (auto& Group : GVRWidescreenHUDGroups)
	{
		FEObject* Object = FindFEObjectByHash(Package->Objects, Group.NameHash);
		if (!Object) continue;
		MoveFEObjectX(Object, Group.Direction * Amount);
		if (Group.NameHash == GVR_HUD_MINIMAP_GROUP) HasMinimapGroup = true;
	}
	return HasMinimapGroup;
}
