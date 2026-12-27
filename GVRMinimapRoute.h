#pragma once

#include "InGameFunctions.h"
#include "Minimap.h"

inline int(__thiscall* GVRMinimapRoute_Render)(void* Minimap, void* Object) = (int(__thiscall*)(void*, void*))ADDR(0x576E80);
inline void(__thiscall* GVRMinimapRoute_SetRect)(void* Renderer, float* Min, float* Max) = (void(__thiscall*)(void*, float*, float*))ADDR(0x6E9CC0);
inline int(__thiscall* GVRMinimapRoute_SetMatrix)(void* Renderer, void* Texture, float* Matrix) = (int(__thiscall*)(void*, void*, float*))ADDR(0x6E9C40);

// --- GVR minimap route (ZGVR_MAP) ---
// GVR draws the race route on the minimap with its own renderer in 640x480 FE units (sub_576E80, when the FE draws object 572181E6),
// from map position globals it reads from the ZGVR_MAP group (cFEngRender::RenderObject). Its route matrix is zoom * (rotation + position) * group scale,
// so the position is scaled with the group (0.85) and GVR's +12/+70 only fit the group's place in the package. Keep GVR's math on that place,
// then move the route and its mask rectangle as far as the widescreen HUD moved the group, and apply the FE layout.
#define _GVRMinimapX ADDR(0xA0B62C) // float, ZGVR_MAP X + 12

#define _GVRMinimapY ADDR(0xA0B630) // float, ZGVR_MAP Y + 70
#define _GVRMinimapScaleX ADDR(0x9D2D64) // float, ZGVR_MAP scale (FE::Object::GetScaleX: a group's Size), multiplies the route matrix and the mask rectangle's size
#define _GVRMinimapScaleY ADDR(0x9D2D68) // float
#define _GVRMinimapMaskOffsetX ADDR(0xA0B96C) // float, mask rectangle centre from the route's position: -32 (scale above 0.85) or -25, set by the route render
#define _GVRMinimapMaskOffsetY ADDR(0xA0B968) // float, -64 or -69
// cFEngRender::RenderObject reads ZGVR_MAP's position and scale once a launch (flag 0xA0B5C3, never cleared). With PCFNGs the PC HUD has no ZGVR_MAP:
// a race on it first read the hidden stand-in's scale (a copy of one of the PC package's groups), which shifted the route on later GVR HUDs and lost it on the PC HUD.
extern float GVRMinimapRouteMoveX;
inline injector::hook_back<decltype(GVRMinimapRoute_Render)> hb_GVRMinimapRoute_Render;
int __fastcall GVRMinimapRoute_Render_Hook(void* Minimap, void*, void* Object);
inline injector::hook_back<decltype(GVRMinimapRoute_SetRect)> hb_GVRMinimapRoute_SetRect;
void __fastcall GVRMinimapRoute_SetRect_Hook(void* Renderer, void*, float* Min, float* Max);
inline injector::hook_back<decltype(GVRMinimapRoute_SetMatrix)> hb_GVRMinimapRoute_SetMatrix;
int __fastcall GVRMinimapRoute_SetMatrix_Hook(void* Renderer, void*, void* Texture, float* Matrix);
