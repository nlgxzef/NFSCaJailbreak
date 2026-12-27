#pragma once

// GVR's SpeedBreakerMeter::Update (0x577A80) hides the meter's group and objects every update, then does PC's update (PC 0x5E5A41 ctor).
// The PC HUD shows them again after it, so the meter works like PC's.
#define SPEEDBREAKERMETER_VTABLE_UPDATE ADDR(0x8C36F0) // SpeedBreakerMeter vtable 0x8C36EC, slot 1: Update(IPlayer*)
#define SPEEDBREAKERMETER_GROUP 44 // FEObject*, HUD_SPEEDBREAKER group (0xE44B5D54)
#define SPEEDBREAKERMETER_OBJECT 48 // FEObject* 0x4CBDC6B4
#define SPEEDBREAKERMETER_BAR 52 // FEMultiImage* 0xE4BA2868, slid by the speedbreaker amount
inline void(__thiscall* SpeedBreakerMeter_Update)(void* Meter, void* Player) = (void(__thiscall*)(void*, void*))ADDR(0x577A80);
inline injector::hook_back<decltype(SpeedBreakerMeter_Update)> hb_SpeedBreakerMeter_Update;
void __fastcall SpeedBreakerMeter_Update_Hook(void* Meter, void*, void* Player);
