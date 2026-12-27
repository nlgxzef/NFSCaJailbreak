#pragma once

#include "InGameFunctions.h"

// --- Rear view mirror and PiP ([Display] RearViewMirrorAndPIP) ---
// GVR removed the code that creates their render textures (PC sub_70DAB0, sub_70DC20, from the render target setup sub_71B3D0), but kept the
// render target table entries (sub_6CB560: entry 4 RVM, entry 6 PiP), the release on device reset (sub_6CB9D0) and the masked quads
// (eRenderFrame_Main: sub_6F5D00 RVM with RVM_MASK, sub_6F5E10 PiP with PIP_MASK). So both drew their mask with an empty texture.
#define RVMPIP_RENDERTARGETS_CALL ADDR(0x6CBC2F) // sub_6CBBF0 (render target setup, also after eResetDevice): call sub_6CB560 (render target table)
#define RVMPIP_RVM_QUAD_CALL ADDR(0x6F5DD6) // sub_6F5D00: call sub_6F5C00 (quad vertices: x, y, width, height in 4:3 screen parts, y up)
#define RVMPIP_PIP_QUAD_CALL ADDR(0x6F5ECA) // sub_6F5E10: call sub_6F5C00

#define _RvmTexture ADDR(0xA78E74) // IDirect3DTexture9* (PC 0xAB0914)
#define _RvmSurface ADDR(0xA78E78) // IDirect3DSurface9*, level 0 of the texture (PC 0xAB0918)
#define _RvmDepth ADDR(0xA78E7C) // IDirect3DSurface9* (PC 0xAB091C)
#define _RvmWidth ADDR(0x9D7C20) // int, GVR keeps 320 (PC 0xA63AD0, set from the screen size)
#define _RvmHeight ADDR(0x9D7C24) // int, 240
#define _RvmFormat ADDR(0x9D7C28) // D3DFORMAT, A8R8G8B8
#define _RvmDepthFormat ADDR(0x9D7C2C) // D3DFORMAT, D24S8
#define _PipTexture ADDR(0xA78EC4) // (PC 0xAB0964)
#define _PipSurface ADDR(0xA78EC8)
#define _PipDepth ADDR(0xA78ECC)
#define _PipWidth ADDR(0x9D7C50) // 256 (PC 0xA63B00)
#define _PipHeight ADDR(0x9D7C54) // 256
#define _PipFormat ADDR(0x9D7C58)
#define _PipDepthFormat ADDR(0x9D7C5C)

inline injector::hook_back<int(__cdecl*)()> hb_RvmPip_RenderTargetTable;
inline injector::hook_back<double(__cdecl*)(float*, float, float, float, float)> hb_RvmPip_RvmQuad;
inline injector::hook_back<double(__cdecl*)(float*, float, float, float, float)> hb_RvmPip_PipQuad;

// GVR's HUD ([HUD] GVRHUDNoMirrorAndPIP): the mirror and PiP read as off and their Interface options are greyed out
#define RVMPIP_GETREARVIEWON_CALL ADDR(0x4A887C) // DALOptions::GetInt: call DALOptions::GetRearviewOn (0x47CDE0), DAL_OPTIONS_REARVIEW_ON
#define RVMPIP_GETPIPON_CALL ADDR(0x4A888E) // DALOptions::GetInt: call DALOptions::GetPipOn (0x47CE00), DAL_OPTIONS_PIP_ON
#define RVMPIP_ADDREARVIEWOPTION_CALL ADDR(0x571266) // FEOptionsStateManager::HandleScreenConstructed (Interface options): AddDalOption(DAL_OPTIONS_REARVIEW_ON)
#define RVMPIP_ADDPIPOPTION_CALL ADDR(0x571272) // AddDalOption(DAL_OPTIONS_PIP_ON)
#define RVMPIP_FEWIDGET_VTABLE_SIZE 15

inline injector::hook_back<bool(__stdcall*)(int*)> hb_RvmPip_GetRearviewOn;
inline injector::hook_back<bool(__stdcall*)(int*)> hb_RvmPip_GetPipOn;
inline injector::hook_back<void(__thiscall*)(void*, int)> hb_RvmPip_AddRearviewOption;
inline injector::hook_back<void(__thiscall*)(void*, int)> hb_RvmPip_AddPipOption;

void RvmPip_Install();
void RvmPip_InstallGVRHUDLock();
float RvmPip_GetPipAspect(); // Width / height of the PiP quad on the screen, in pixels
