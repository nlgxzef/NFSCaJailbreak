#pragma once

#include "InGameFunctions.h"
#include "FEObject.h"
#include "Defines.h"
#include "FEMinList.h"
#include "FEPackage.h"
#include "cFEng.h"

struct WidescreenHUDKey
{
	float Original;
	float Written;
};

extern std::map<float*, WidescreenHUDKey> WidescreenHUDKeys;
float ParseHudAspectRatioConstraint(std::string Value);
#define TRIPLE_SCREEN_MIN_ASPECT 3.7f // 3 x 5:4 and wider, 32:9 is one screen
float GetHUDAspectRatio();
#define HUD_WIDESCREEN_MOVE 120.0f // How far the widescreen scripts move the HUD sides, meant for 16:9 but too far for it
float GetWidescreenHUDScale();
void ScaleWidescreenHUDKey(float* X, float Scale);
void ScaleWidescreenHUDBaseKey(float* X, float Origin, float Scale);
void ScaleWidescreenHUDScript(FEObject* Object, Hash ScriptHash, float Scale);
void ScaleWidescreenHUDResponses(FEPackage* Package, FEMinList& Responses, FEObject* Owner, Hash Message, float Scale);
void ScaleWidescreenHUDObjects(FEPackage* Package, FEMinList& List, Hash Message, float Scale);
void ScaleWidescreenHUDPackage(FEPackage* Package, Hash Message);
inline injector::hook_back<decltype(cFEng_QueuePackageMessage)> hb_HudPopup_QueuePackageMessage;
void __fastcall HudPopup_QueuePackageMessage_Hook(void* cFEng, void*, Hash Message, void* Object, FEPackage* Package, int Arg4, int Arg5);

// GVR's HUD groups outside LEFT_GROUP_MOVER and RIGHT_GROUP_MOVER (HUD_SingleRace.fng), the widescreen scripts don't move them. Move them like the movers (120 units for 16:9).
#define GVR_HUD_MINIMAP_GROUP 0xC2AC2745 // Ring, mask, track map and icons together

struct GVRWidescreenHUDGroup
{
	Hash NameHash;
	float Direction;
};

extern GVRWidescreenHUDGroup GVRWidescreenHUDGroups[];
bool MoveGVRWidescreenHUDGroups(FEPackage* Package, float Amount);
