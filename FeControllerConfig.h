#pragma once

#include "ArcadeCareer.h"
#include "Defines.h"
#include "MenuScreen.h"

struct FeControllerConfig : MenuScreen
{
	ArrayScroller Scroller;
	BYTE Unknown48[0x90];
	bool IsAssigning;
	int DeviceType; // eInputDeviceType
};

#define FECONTROLLERCONFIG_CREATESLOTS_CALL ADDR(0x572302) // Constructor
inline injector::hook_back<int(__thiscall*)(FeControllerConfig*)> hb_FeControllerConfig_CreateSlots; // 0x56E7E0
int __fastcall FeControllerConfig_CreateSlots_Hook(FeControllerConfig* Screen);
#define FECONTROLLERCONFIG_TOGGLEASSIGNING_CALL ADDR(0x57252C) // NotificationMessage
inline injector::hook_back<void(__thiscall*)(FeControllerConfig*)> hb_FeControllerConfig_ToggleAssigning; // 0x552CE0
void __fastcall FeControllerConfig_ToggleAssigning_Hook(FeControllerConfig* Screen);
#define FECONTROLLERCONFIG_CLEARBINDING_CALL ADDR(0x5724FC) // NotificationMessage
inline injector::hook_back<int(__thiscall*)(FeControllerConfig*)> hb_FeControllerConfig_ClearBinding; // 0x536D30
int __fastcall FeControllerConfig_ClearBinding_Hook(FeControllerConfig* Screen);
static_assert(offsetof(FeControllerConfig, Scroller) == 40);
static_assert(offsetof(FeControllerConfig, IsAssigning) == 216);
static_assert(offsetof(FeControllerConfig, DeviceType) == 220);
