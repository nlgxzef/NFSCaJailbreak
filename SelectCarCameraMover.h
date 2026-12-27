#pragma once

struct SelectCarCameraMover;

#define SELECTCARCAMERAMOVER_RADIUS_MAX_COMPARE ADDR(0x46F731) // SelectCarCameraMover::Update: fcom flt_8AF3C4 (12.0): the value's address
#define SELECTCARCAMERAMOVER_RADIUS_MAX_LOAD ADDR(0x46F740) // fld flt_8AF3C4
#define SELECTCARCAMERAMOVER_PC_RADIUS_MAX 6.25f // PC's SCC_RadiusMax
#define SELECTCARCAMERAMOVER_GVR_RADIUS_MAX 12.0f
#define SELECTCARCAMERAMOVER_VTABLE_UPDATE ADDR(0x8AFDB0) // 0x46F5F0

inline void(__thiscall* SelectCarCameraMover_SetVRotateSpeed)(SelectCarCameraMover* Mover, float Speed, bool ResetData) = (void(__thiscall*)(SelectCarCameraMover*, float, bool))ADDR(0x466980);
inline void(__thiscall* SelectCarCameraMover_SetHRotateSpeed)(SelectCarCameraMover* Mover, float Speed, bool ResetData) = (void(__thiscall*)(SelectCarCameraMover*, float, bool))ADDR(0x4669B0);
inline void(__thiscall* SelectCarCameraMover_SetZoomSpeed)(SelectCarCameraMover* Mover, float Speed, bool ResetData) = (void(__thiscall*)(SelectCarCameraMover*, float, bool))ADDR(0x4669E0);

inline injector::hook_back<void(__thiscall*)(SelectCarCameraMover* Mover, float Time)> hb_SelectCarCameraMover_Update;
void __fastcall SelectCarCameraMover_Update_Hook(SelectCarCameraMover* Mover, void*, float Time);
