#include "stdafx.h"
#include "GTrigger.h"
#include "Interfaces.h"
#include "DebugLog.h"
#include "ArcadeCareer.h"
#include "GCareer.h"
#include "Settings.h"
#include "ScreenPrintf.h"
#include "WCollisionAssets.h"

// 0x5FFE60 (GTrigger::HandleEvent, simable entered the trigger)
// GVR removed the trigger enter message, which runs the race scripts' trigger handlers (checkpoints, finish line, race engage triggers),
// and handles race checkpoint triggers with its own checkpoint system instead. Send the message like PC.
void __stdcall GTrigger_SendEnterMessage(GTrigger* Trigger, ISimable* Simable)
{
	DWORD Message[6] = { 1168026613, 0, sizeof(Message), 0, Attrib_Instance_GetCollectionKey(&Trigger->mGameplay), (DWORD)Simable->mHandle }; // MNotifyTriggerEnter
	Hermes_Message_Enqueue(Message, 0x20D60DBF, 0);
}

enum : DWORD { ASM_5FFEB5 = ADDR(0x5FFEB5) };
void __declspec(naked) GTrigger_SendEnterMessageCodeCave()
{
	_asm
	{
		pushad
		push edi // Simable
		push esi // GTrigger
		call GTrigger_SendEnterMessage
		popad
		push ASM_5FFEB5 // Inside trigger message
		retn
	}
}

// 0x5ED6CB (GTrigger::GTrigger, triggers made from the templates below)
// GVR flags car lots, custom shops, safehouses, speedtraps, finish lines, encounter targets, tollbooths, money bags,
// area unlocks and crew defectors 0x2000 and turns them all off, with no map icons. So encounters have no finish lines to choose
// (GManager::RefreshRandomEncounterIcons looks for 0x400 triggers). Set them up like PC: their flags, map icons and tollbooths off.
// Returns true to go on to the icon's lock check (0x5ED51D), false to end the constructor (0x5ED5A1).
static void SetTriggerIcon(GTrigger* Trigger, int IconType, const float* Position, unsigned int Colour, const char* Texture)
{
	Trigger->mIcon = GManager_AllocIcon(GetGManager(), (short)IconType, Position, 0.0f, false);
	if (!Trigger->mIcon) return;
	Trigger->mIcon->mColour = Colour;
	Trigger->mIcon->mTexHash = bStringHash(Texture);
}

bool __stdcall GTrigger_SetupTemplate(GTrigger* Trigger)
{
	const float* Position = (const float*)Attrib_Instance_GetAttributePointer(&Trigger->mGameplay, ATTRIB_POSITION, 0);
	if (!Position) Position = (const float*)Attrib_DefaultDataArea(0x10);

	if (GRuntimeInstance_IsDerivedFromTemplate(Trigger, TEMPLATE_ZONE_CARLOT))
	{
		Trigger->mFlags |= 0x2000;
		SetTriggerIcon(Trigger, 11, Position, 0xFF00A0C6, "MINIMAP_ICON_CAR_LOT");
		return false;
	}
	if (GRuntimeInstance_IsDerivedFromTemplate(Trigger, TEMPLATE_ZONE_CUSTOMSHOP))
	{
		Trigger->mFlags |= GRUNTIMEINSTANCE_FLAG_CUSTOMSHOP;
		SetTriggerIcon(Trigger, 12, Position, 0xFFF0C000, "MINIMAP_ICON_CHOP_SHOP");
		return true;
	}
	if (GRuntimeInstance_IsDerivedFromTemplate(Trigger, TEMPLATE_ZONE_SAFEHOUSE))
	{
		Trigger->mFlags |= 0x8000;
		SetTriggerIcon(Trigger, 10, Position, 0xFF66BA44, "SAFEHOUSE_ICON");
		return false;
	}
	if (GRuntimeInstance_IsDerivedFromTemplate(Trigger, TEMPLATE_SPEEDTRAP))
	{
		Trigger->mFlags |= 0x100;
		bool* OpenWorldSpeedTrap = (bool*)Attrib_Instance_GetAttributePointer(&Trigger->mGameplay, ATTRIB_OPENWORLDSPEEDTRAP, 0);
		if (OpenWorldSpeedTrap && *OpenWorldSpeedTrap)
		{
			SetTriggerIcon(Trigger, 15, Position, 0xFFF29010, "MINIMAP_ICON_SPEEDTRAP");
			return true;
		}
		SetTriggerIcon(Trigger, 16, Position, 0xFFF29010, "MINIMAP_ICON_SPEEDTRAP");
		if (Trigger->mIcon) Trigger->mIcon->mFlags = (Trigger->mIcon->mFlags & 0xBE) | 0x40;
		return false;
	}
	if (GRuntimeInstance_IsDerivedFromTemplate(Trigger, TEMPLATE_FINISHLINE) || GRuntimeInstance_IsDerivedFromTemplate(Trigger, TEMPLATE_ENCOUNTERTARGET))
	{
		Trigger->mFlags |= GRUNTIMEINSTANCE_FLAG_ACTIVITY_TRIGGER;
		return true;
	}
	if (GRuntimeInstance_IsDerivedFromTemplate(Trigger, TEMPLATE_TIME_BONUS_CHECKPOINT))
	{
		Trigger->mFlags |= 0x810;
		SetTriggerIcon(Trigger, 19, Position, 0xFFF29010, "MINIMAP_ICON_CHECKPOINT");
		if (Trigger->mTriggerEnabled)
		{
			WCollisionAssets_RemoveTrigger(*(void**)_WCollisionAssets, &Trigger->mWorldTrigger);
			Trigger->mTriggerEnabled = nullptr;
		}
		WTrigger_Disable(&Trigger->mWorldTrigger);
		GTrigger_ClearParticleEffects(Trigger);
		Trigger->mEnabled = false;
		return false;
	}
	if (GRuntimeInstance_IsDerivedFromTemplate(Trigger, TEMPLATE_MONEYBAG)) Trigger->mFlags |= 0x1000;
	else if (GRuntimeInstance_IsDerivedFromTemplate(Trigger, TEMPLATE_AREAUNLOCKTRIGGER)) SetTriggerIcon(Trigger, 17, Position, 0xFFFC9010, "MINIMAP_ICON_CIRCUIT");
	else if (GRuntimeInstance_IsDerivedFromTemplate(Trigger, TEMPLATE_CREW_DEFECTOR_TRIGGER))
	{
		SetTriggerIcon(Trigger, 21, Position, 0xFFFC9010, "MINIMAP_ICON_EVENT");
		Trigger->mFlags |= 0x40;
	}
	return true;
}

enum : DWORD { ASM_5ED51D = ADDR(0x5ED51D), ASM_5ED5A1 = ADDR(0x5ED5A1) };
__declspec(naked) void GTrigger_SetupTemplateCodeCave()
{
	_asm
	{
		push ebp // GTrigger*
		call GTrigger_SetupTemplate
		test al, al
		jz Done
		push ASM_5ED51D
		retn
	Done:
		push ASM_5ED5A1
		retn
	}
}


void GTrigger_SetAvailable(GTrigger* Trigger, bool Available)
{
	if (Available)
	{
		if (!Trigger->mTriggerEnabled)
		{
			WCollisionAssets_AddTrigger(*(void**)_WCollisionAssets, &Trigger->mWorldTrigger);
			Trigger->mTriggerEnabled = (void*)1;
			WTrigger_Enable(&Trigger->mWorldTrigger);
			if (!(Trigger->mFlags & GRUNTIMEINSTANCE_FLAG_NOPARTICLES)) GTrigger_CreateAllParticleEffects(Trigger);
			Trigger->mEnabled = true;
		}
		if (Trigger->mIcon) Trigger->mIcon->mFlags |= GICON_FLAG_ENABLED | GICON_FLAG_SHOWN;
	}
	else
	{
		if (Trigger->mTriggerEnabled)
		{
			WCollisionAssets_RemoveTrigger(*(void**)_WCollisionAssets, &Trigger->mWorldTrigger);
			Trigger->mTriggerEnabled = nullptr;
			WTrigger_Disable(&Trigger->mWorldTrigger);
			GTrigger_ClearParticleEffects(Trigger);
			Trigger->mEnabled = false;
		}
		if (Trigger->mIcon) Trigger->mIcon->mFlags &= ~(GICON_FLAG_ENABLED | GICON_FLAG_SHOWN);
	}
}

// --- Tollbooth icons (TollboothIconFix) --- commented out: the icons show up without it
// static bool IsSectionLoaded(int SectionID)
// {
//	if (SectionID < 0) return false;
//	TrackStreamingSection* Section = TrackStreamer_FindSection((void*)_TheTrackStreamer, SectionID);
//	return Section && Section->Status == TRACKSTREAMINGSECTION_ACTIVATED;
// }

// static bool IsTollbooth(GRuntimeInstance* Instance)
// {
//	if (!(Instance->mFlags & GRUNTIMEINSTANCE_FLAG_NOPARTICLES)) return false; // Only triggers have it (GTrigger::NotifyCollisionPackLoaded relies on it too)
//	GIcon* Icon = ((GTrigger*)Instance)->mIcon;
//	return Icon && Icon->mType == GICON_TYPE_TOLLBOOTH;
// }

// static bool IsIconShown(GIcon* Icon)
// {
//	return (Icon->mFlags & (GICON_FLAG_ENABLED | GICON_FLAG_SHOWN)) == (GICON_FLAG_ENABLED | GICON_FLAG_SHOWN);
// }

// static void LogTollbooth(const char* When, GTrigger* Trigger)
// {
//	GIcon* Icon = Trigger->mIcon;
//	DebugLog("Tollbooth icon: %s, %08X at %.0f %.0f, sections %d (%d) %d (%d), flares %d %d, shown %d", When,
//		Attrib_Instance_GetCollectionKey(&Trigger->mGameplay), Icon->mPosition[0], Icon->mPosition[1],
//		Icon->mSectionID, IsSectionLoaded(Icon->mSectionID), Icon->mCombSectionID, IsSectionLoaded(Icon->mCombSectionID),
//		Trigger->mParticleEffect[0] != nullptr, Trigger->mParticleEffect[1] != nullptr, IsIconShown(Icon));
// }

// // 0x606110 (Game_SpawnIcons): the game makes the flares of the tollbooths in loaded sections, but doesn't show their icons
// void __fastcall GTrigger_RefreshParticleEffects_SpawnIcons_Hook(GTrigger* Trigger, void*)
// {
//	GTrigger_RefreshParticleEffects(Trigger);
//	if (!IsTollbooth(Trigger)) return;

//	if (IsSectionLoaded(Trigger->mIcon->mSectionID) || IsSectionLoaded(Trigger->mIcon->mCombSectionID)) Trigger->mIcon->mFlags |= GICON_FLAG_ENABLED | GICON_FLAG_SHOWN;
//	LogTollbooth("race start", Trigger);
// }

// // 0x5E6F39, 0x5E6F4C (track streamer's section callback)
// void GTrigger_NotifyCollisionPackLoaded_Hook(int SectionID, bool Loaded)
// {
//	GTrigger* Tollbooths[64];
//	bool WasShown[64];
//	int NumTollbooths = 0;

//	GRuntimeInstance* First = *(GRuntimeInstance**)_RuntimeInstances;
//	GRuntimeInstance* Instance = First;
//	while (Instance && NumTollbooths < _countof(Tollbooths))
//	{
//		if (IsTollbooth(Instance))
//		{
//			GTrigger* Trigger = (GTrigger*)Instance;
//			if (Trigger->mIcon->mSectionID == SectionID || Trigger->mIcon->mCombSectionID == SectionID)
//			{
//				Tollbooths[NumTollbooths] = Trigger;
//				WasShown[NumTollbooths++] = IsIconShown(Trigger->mIcon);
//			}
//		}
//		Instance = Instance->mNext;
//		if (Instance == First) break;
//	}

//	GTrigger_NotifyCollisionPackLoaded(SectionID, Loaded);

//	for (int i = 0; i < NumTollbooths; i++)
//	{
//		GTrigger* Trigger = Tollbooths[i];
//		GIcon* Icon = Trigger->mIcon;
//		if (Loaded)
//		{
//			// The game skips the icon when it can't make the flares or find the ground under them
//			Icon->mFlags |= GICON_FLAG_ENABLED | GICON_FLAG_SHOWN;
//		}
//		else if (WasShown[i])
//		{
//			// Keep it while the tollbooth's other section is still loaded
//			int OtherSectionID = Icon->mSectionID == SectionID ? Icon->mCombSectionID : Icon->mSectionID;
//			if (OtherSectionID != SectionID && IsSectionLoaded(OtherSectionID))
//			{
//				GTrigger_RefreshParticleEffects(Trigger);
//				Icon->mFlags |= GICON_FLAG_ENABLED | GICON_FLAG_SHOWN;
//			}
//		}
//		LogTollbooth(Loaded ? "section loaded" : "section unloaded", Trigger);
//	}
// }
