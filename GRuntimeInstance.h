#pragma once

#include "Attrib.h"
#include "Defines.h"

// PS3 symbols, same layout on PC and Arcade
struct GRuntimeInstance
{
	void* vtable;
	AttribInstance mGameplay; // Attrib::Gen::gameplay base
	WORD mFlags;
	WORD mNumConnected;
	void* mConnected; // GRuntimeInstance::ConnectedInstance*
	GRuntimeInstance* mPrev;
	GRuntimeInstance* mNext;
};

#define GRUNTIMEINSTANCE_FLAG_SPEEDTRAP 0x100

inline bool(__thiscall* GRuntimeInstance_IsDerivedFromTemplate)(GRuntimeInstance* Instance, Hash TemplateKey) = (bool(__thiscall*)(GRuntimeInstance*, Hash))ADDR(0x5D63C0);

#define GRUNTIMEINSTANCE_FLAG_ACTIVITY_TRIGGER 0x400 // GObjectIterator<GTrigger>(0x400), triggers RefreshRandomEncounterIcons looks at

// --- Trigger availability ([Race] TriggerAvailability) ---
// PC's GManager trigger refresh (PC 0x648090, no symbol) turns on the race engage triggers of available career events,
// and the car lots and safehouses of the player crew's territories, with their map icons (GIcon enabled + shown).
// GVR removed it with all its calls, so event icons stayed hidden on the minimap and world map and their triggers stayed off.
#define GRUNTIMEINSTANCE_FLAG_ENGAGE 0x200 // Race engage trigger (GTrigger::GTrigger)
#define GRUNTIMEINSTANCE_FLAG_CARLOT 0x2000 // Also GVR's flag for the special triggers it turns off (without PCTriggers)
#define GRUNTIMEINSTANCE_FLAG_CUSTOMSHOP 0x4000
#define GRUNTIMEINSTANCE_FLAG_SAFEHOUSE 0x8000

#define GRUNTIMEINSTANCE_FLAG_NOPARTICLES 0x10
static_assert(sizeof(GRuntimeInstance) == 0x24);
static_assert(offsetof(GRuntimeInstance, mFlags) == 20);
static_assert(offsetof(GRuntimeInstance, mNext) == 32);
