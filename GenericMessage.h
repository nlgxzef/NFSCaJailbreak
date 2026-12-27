#pragma once

#include "Defines.h"
#include "FEObject.h"
#include "FEngHud.h"
#include "IPlayer.h"

struct GenericMessage
{
	BYTE HudElementAndInterface[0x30];
	FEObject* PrimaryGroup;    // GENERICMESSAGEPRIMARY1
	FEObject* PrimaryHeader;   // HEADER1
	FEObject* PrimaryBody;     // SUBHEADER_1
	FEObject* Icon;            // FLASHER_ICON1
	FEObject* Pulse;           // MAINFLASHER_PULSE1
	FEObject* IconGroup;       // MASTER_FLASHER_ICON_GROUP
	FEObject* SecondaryGroup;  // GENERICMESSAGESECONDARY1
	FEObject* SecondaryHeader; // HEADERSECONDARY1
	FEObject* SecondaryBody;   // SUBHEADERSECONDARY_1
	GenericMessageData Primary[2];
	GenericMessageData Secondary[2];
};
static_assert(offsetof(GenericMessage, Primary) == 84);
static_assert(offsetof(GenericMessage, Secondary) == 332);
#define GENERICMESSAGE_VTABLE_UPDATE (ADDR(0x8C3620) + 4)
#define GENERICMESSAGE_INTERFACE 0x28 // IGenericMessage (vtable 0x8C3630)
#define GENERICMESSAGE_VTABLE_REQUEST (ADDR(0x8C3630) + 4) // RequestGenericMessage 0x585C30
#define GENERICMESSAGE_SCRIPT_HIDE 0x16A259 // The script GVR's stop (0x57D9E0) runs on a message's group

inline injector::hook_back<bool(__thiscall*)(void* Interface, const char* Text, Hash Icon, Hash Script, int Mode, int Placement, int Priority)> hb_GenericMessage_Request;
bool __fastcall GenericMessage_Request_Hook(void* Interface, void*, const char* Text, Hash Icon, Hash Script, int Mode, int Placement, int Priority);

inline injector::hook_back<void(__thiscall*)(GenericMessage* Element, IPlayer* Player)> hb_GenericMessage_Update;
void __fastcall GenericMessage_Update_Hook(GenericMessage* Element, void*, IPlayer* Player);
