#pragma once

#include "InGameFunctions.h"
#include "Attrib.h"
#include "GRaceParameters.h"
#include "DrawCar.h"
#include "Defines.h"
#include "GIcon.h"
#include "GRuntimeInstance.h"
#include "ISimable.h"
#include "WTrigger.h"

// PS3 symbols, Arcade offsets (GVR added fields after mDirection, PS3: mTriggerEnabled at 0x70, mIcon at 0x9C)
struct GTrigger : GRuntimeInstance
{
	WTrigger mWorldTrigger;
	float mDirection[3];
	BYTE Unknown70[0xC];
	void* mTriggerEnabled; // WGridNodeElemTag, the trigger is in the collision grid
	BYTE Unknown80[0x24];
	void* mParticleEffect[2]; // AcidEffect*
	GIcon* mIcon;
	bool mEnabled;
};

static_assert(offsetof(GTrigger, mWorldTrigger.Position) == 84);
static_assert(offsetof(GTrigger, mDirection) == 100);
static_assert(offsetof(GTrigger, mTriggerEnabled) == 0x7C);
static_assert(offsetof(GTrigger, mIcon) == 0xAC);
static_assert(offsetof(GTrigger, mEnabled) == 0xB0);

// Trigger templates (gameplay vault)
#define TEMPLATE_ZONE_CARLOT 0x73049919
#define TEMPLATE_ZONE_CUSTOMSHOP 0x4698966B
#define TEMPLATE_ZONE_SAFEHOUSE 0x326427BB
#define TEMPLATE_SPEEDTRAP 0xB05871D3
#define TEMPLATE_FINISHLINE 0x45E28759
#define TEMPLATE_ENCOUNTERTARGET 0xE8A74DDC
#define TEMPLATE_TIME_BONUS_CHECKPOINT 0x76720F56
#define TEMPLATE_MONEYBAG 0xA3E939E9
#define TEMPLATE_AREAUNLOCKTRIGGER 0x98217DBF
#define TEMPLATE_CREW_DEFECTOR_TRIGGER 0x0ADCBD4B

#define _WCollisionAssets ADDR(0xB40CA0) // WCollisionAssets* WCollisionAssets::sWCollisionAssets
inline void(__thiscall* GTrigger_ClearParticleEffects)(GTrigger* Trigger) = (void(__thiscall*)(GTrigger*))ADDR(0x5D0400);

bool __stdcall GTrigger_SetupTemplate(GTrigger* Trigger);
void GTrigger_SetupTemplateCodeCave();

void __stdcall GTrigger_SendEnterMessage(GTrigger* Trigger, struct ISimable* Simable);
void GTrigger_SendEnterMessageCodeCave();

inline void(__thiscall* GTrigger_CreateAllParticleEffects)(GTrigger* Trigger) = (void(__thiscall*)(GTrigger*))ADDR(0x5D6750);
inline void(__thiscall* GTrigger_RefreshIconColor)(GTrigger* Trigger) = (void(__thiscall*)(GTrigger*))ADDR(0x5DDB70); // The event icon's color from DALWorldMap
inline bool(__thiscall* GCareerTrack_GetIsAvailable)(void* Track) = (bool(__thiscall*)(void*))ADDR(0x5FCCB0);

// --- Tollbooth icons (TollboothIconFix) --- commented out: the icons show up without it
// // Tollbooths (Most Wanted's name) are the triggers that add time, time_bonus_checkpoint in the game's data. Checkpoints are the race's own goals.
// // The game only shows a tollbooth's icon when one of its two map sections (its own and the combined one) loads during the race,
// // and hides it when either of them unloads. Tollbooths in sections that are already loaded at the start never got an icon.
// #define GICON_TYPE_TOLLBOOTH 19

// // PS3 symbols (TrackStreamer::FindSection 0x732490 walks 0x5C byte sections)
// struct TrackStreamingSection
// {
//	BYTE Unknown0[8];
//	short SectionNumber;
//	short UnknownA;
//	int Status;
//	BYTE Unknown10[0x4C];
// };

// static_assert(offsetof(TrackStreamingSection, SectionNumber) == 0x8);
// static_assert(offsetof(TrackStreamingSection, Status) == 0xC);
// static_assert(sizeof(TrackStreamingSection) == 0x5C);

// #define TRACKSTREAMINGSECTION_ACTIVATED 4 // GManager::SpawnAllLoadedSectionIcons (0x5E4070)

// inline TrackStreamingSection*(__thiscall* TrackStreamer_FindSection)(void* TrackStreamer, int SectionNumber) = (TrackStreamingSection*(__thiscall*)(void*, int))0x732490;
// inline void(__thiscall* GTrigger_RefreshParticleEffects)(GTrigger* Trigger) = (void(__thiscall*)(GTrigger*))0x5DDD30;
// #define GTRIGGER_REFRESHPARTICLEEFFECTS_CALL_SPAWNICONS 0x606110 // Game_SpawnIcons, the race's start and restart

// inline void(*GTrigger_NotifyCollisionPackLoaded)(int SectionID, bool Loaded) = (void(*)(int, bool))0x5DDDF0;
// #define GTRIGGER_NOTIFYCOLLISIONPACKLOADED_CALL_1 0x5E6F39
// #define GTRIGGER_NOTIFYCOLLISIONPACKLOADED_CALL_2 0x5E6F4C

// void __fastcall GTrigger_RefreshParticleEffects_SpawnIcons_Hook(GTrigger* Trigger, void*);
// void GTrigger_NotifyCollisionPackLoaded_Hook(int SectionID, bool Loaded);

void GTrigger_SetAvailable(GTrigger* Trigger, bool Available);
