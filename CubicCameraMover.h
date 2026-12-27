#pragma once

#define CUBICCAMERAMOVER_UPDATE_CHOPPERNOISE ADDR(0x46ED3D)
#define CUBICCAMERAMOVER_UPDATE_TERRAINVELOCITYNOISE ADDR(0x46ED6C)

// [Race] PCChaseCamera: CubicCameraMover's "call GVR_UseScriptIntroNIS; test al, al; jnz" picks the lagging PC camera when true
#define CHASECAMERA_USESCRIPTINTRONIS_CALL_1 ADDR(0x45DD21) // sub_45DB80
#define CHASECAMERA_USESCRIPTINTRONIS_CALL_2 ADDR(0x46E0EA) // CubicCameraMover::Update
inline bool(__cdecl* GVR_UseScriptIntroNIS)() = (bool(__cdecl*)())ADDR(0x647E50); // GVR's career races

bool __cdecl ChaseCamera_UseScriptIntroNIS_Hook();
