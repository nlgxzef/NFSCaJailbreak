#include "stdafx.h"
#include "DALIDs.h"
#include "FEngHud.h"
#include "DebugLog.h"
#include "Settings.h"
#include "VideoSettings.h"
#include "WidescreenHUD.h"
#include "PCFNGs.h"
#include "ArcadeCareer.h"
#include "GlobalVariables.h"
#include "CameraMover.h"
#include "eViewPlatInfo.h"
#include "GenericMessage.h"
#include "TimeExtension.h"

// The HUD package may stay loaded for the next race: the group, its data and the element tell a reloaded one apart.
static void UpdateDriftFlasherOffset(GenericMessage* Element)
{
	static GenericMessage* MovedElement = nullptr;
	static FEObject* MovedGroup = nullptr;
	static FEObjData* MovedData = nullptr;

	FEObject* Group = Element->PrimaryGroup;
	if (!Group || !Group->pData) return;
	bool Moved = MovedElement == Element && MovedGroup == Group && MovedData == Group->pData;
	bool Move = HasTimeExtensionFlasher(Element) && IsPCHudDriftEvent();
	if (Move == Moved) return;

	MoveFEObjectY(Group, Move ? DRIFT_FLASHER_OFFSET : -DRIFT_FLASHER_OFFSET);
	MovedElement = Move ? Element : nullptr;
	MovedGroup = Move ? Group : nullptr;
	MovedData = Move ? Group->pData : nullptr;
}

// 0x8C3634 (GenericMessage's IGenericMessage vtable, RequestGenericMessage 0x585C30)
bool __fastcall GenericMessage_Request_Hook(void* Interface, void*, const char* Text, Hash Icon, Hash Script, int Mode, int Placement, int Priority)
{
	GenericMessage* Element = (GenericMessage*)((BYTE*)Interface - GENERICMESSAGE_INTERFACE);
	if (Placement == 1 && IsPCHudDriftEvent())
	{
		if (Icon == TimeBonusIcon || Icon == CheckpointIcon)
		{
			for (GenericMessageData& Message : Element->Primary) // Make room: drift's messages go, as GVR's own stop (0x57D9E0) does it
			{
				if (!Message.State || IsTimeExtensionFlasher(Message)) continue;
				if ((Message.State == 2 || Message.State == 3) && Message.MessageGroup) FEObject_SetScript(Message.MessageGroup, GENERICMESSAGE_SCRIPT_HIDE, true);
				Message.State = 0;
			}
		}
		else if (!Icon && HasTimeExtensionFlasher(Element)) return false;
	}
	return hb_GenericMessage_Request.fun(Interface, Text, Icon, Script, Mode, Placement, Priority);
}

void __fastcall GenericMessage_Update_Hook(GenericMessage* Element, void*, IPlayer* Player)
{
	hb_GenericMessage_Update.fun(Element, Player);
	if (!Player) return;

	UpdateDriftFlasherOffset(Element);
	for (GenericMessageData* Messages : { Element->Primary, Element->Secondary })
	{
		for (int i = 0; i < 2; i++)
		{
			GenericMessageData& Message = Messages[i];
			if (Message.State != 2 || Message.Icon != CheckpointIcon || !Message.MessageGroup) continue;
			FEObject* Body = Message.MessageGroup == Element->PrimaryGroup ? Element->PrimaryBody : Message.MessageGroup == Element->SecondaryGroup ? Element->SecondaryBody : nullptr;
			if (!Body) continue;
			float TimeLeft = 0.0f; // GVR's time left in Arcade Career races
			if (!TimeExtension_GetRaceTime_Hook((void*)_gTheDALManager, nullptr, DAL_RACER_RACE_TIME, &TimeLeft, Player->GetSettingsIndex(), -1, -1)) continue;
			if (TimeLeft < 0.0f) TimeLeft = 0.0f;
			int Ticks = (int)(TimeLeft * 4000.0f + 0.5f); // Timer: 4000 ticks a second, as the checkpoint handler prints it
			char Value[16];
			Timer_PrintToHUDString(&Ticks, Value, 4);
			FEPrintfObject(Body, "%s", Value);
		}
	}
}
