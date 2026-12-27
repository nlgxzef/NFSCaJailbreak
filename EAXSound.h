#pragma once

#include "DALIDs.h"
#include "Settings.h"
#include "InGameFunctions.h"

#define _SFXCTL_MasterVol_VolumesSet ADDR(0xA01678) // bool, GVR: its car and sound effects volumes are set (SFXCTL_MasterVol::UpdateParams)

// --- Music (SFXObj_PFEATrax): the interactive music projects. CB_Mus_0 = licensed songs and ambience, CB_Mus_3 = crew and canyon score, CB_Mus_1/2 = pursuit (PS3 DoTransition).
// GVR's RefreshAndSetPFSTATE (0x4F8780) picks licensed music for every race type; PC's (0x53E1E0) picks the score by race type.
enum ePFSTATE
{
	PFSTATE_NONE = 0,
	PFSTATE_LICENSED = 1,
	PFSTATE_AMBIENCE = 2,
	PFSTATE_PURSUIT = 4,
	PFSTATE_CREW = 8,
	PFSTATE_CANYON = 16,
};
#define PFSTATE_BUSY 0x40

#define SFXOBJ_PFEATRAX_REFRESHANDSETPFSTATE ADDR(0x4F8780)

// [Audio] PCRaceMusic = 2: the Composed Music option (on = PC's music for each race type, off = GVR's licensed songs), saved where the video settings go
#define COMPOSED_MUSIC_SECTION "Audio"
#define COMPOSED_MUSIC_NAME "ComposedMusic"
bool GetComposedMusic();

// --- NaN cars and positional audio ---
// Hitting a cop or traffic car can leave a car's state NaN (Result_MilesDriven 1.#R, AVelocityQuantizer range errors, the HUD's -2147483648).
// The next EAXSound::Update then gives the positional audio's pan angle lookup (sub_454850, a bASin-like table lookup returning a bAngle)
// a NaN, which reads its table out of bounds at 0x45491C and the game shuts down.
#define EAXSOUND_UPDATE_CALL ADDR(0x653115) // Main loop (sub_652DB0): call EAXSound::Update(float dt)
#define EAXSOUND_PANANGLE_CALL ADDR(0x4D1BB1) // sub_4D1B40 (a sound's pan from the listener): call sub_454850(float), the angle from the listener to the sound
inline injector::hook_back<short(__cdecl*)(float)> hb_EAXSound_PanAngle;
short __cdecl EAXSound_PanAngle_Hook(float Value);

#define EAXSOUND_STARTNEWGAMEPLAY ADDR(0x4E5AC0)
#define EAXSOUND_INITINGAME ADDR(0x4E6490)
#define EAXSOUND_INITFRONTEND ADDR(0x4E6100)
#define EAXSOUND_UNLOADINGAME ADDR(0x4E5670) // TrackLoader::Unload, through 0x4E5740
#define EAXSOUND_UNLOADINGAMESOUNDBANKS ADDR(0x4E6630) // RegionLoader::Unload
#define EAXSOUND_UNLOADFRONTENDSOUNDBANKS ADDR(0x4E62A0) // BeginGameFlowUnloadingFrontEnd

#define _EAXSound_StateMgrs ADDR(0x9FF360) // CSTATEMGR_Base*[13]
#define _EAXSound_mInstance ADDR(0x9FF3B8) // EAXSound*: sound mode at +104, the last one at +108 (1 front end, 5 in game)

// 0x4D2E10 (1 reference)
inline const GameAddress EAXSound_IsAudioModeAvailable_Calls[] =
{
	0x571114,
};

// 0x4CBDA0 (EAXSound::PlayUISoundFX, 30 references)
inline const GameAddress EAXSound_PlayUISoundFX_Calls[] =
{
	0x41228C, // AIWingman_HandleActivateWingmanButtonPressed
	0x41250A, // AIWingman_UpdateActivationAllowed
	0x426A64, // sub_426880
	0x48EA61, // EasterEggs_Unlock
	0x530C41, // sub_530B80
	0x5767A3, // sub_576770
	0x5767F3, // sub_5767C0
	0x578CBD, // sub_578B80
	0x578E13, // sub_578B80
	0x579641, // sub_579550
	0x57C198, // sub_57C120
	0x58071D, // sub_580650
	0x580907, // sub_580820
	0x580A0C, // sub_580910
	0x5AE7C4, // sub_5AE7B0
	0x5AE7D4, // sub_5AE7B0
	0x5AE836, // sub_5AE810
	0x5AE847, // sub_5AE810
	0x5B814B, // sub_5B8130
	0x5BEDE1, // sub_5BED70
	0x5BEDFB, // sub_5BED70
	0x5BEE61, // sub_5BED70
	0x5BEE95, // sub_5BED70
	0x5BEEB9, // sub_5BED70
	0x5BEF01, // sub_5BED70
	0x5BEF52, // sub_5BED70
	0x5BEF7F, // sub_5BED70
	0x5BEF8D, // sub_5BED70
	0x609456, // sub_609360
	0x65912A, // sub_658CA0
};

extern void(__thiscall* EAXSound_StartNewGamePlay_Original)(void*);

extern void(__cdecl* EAXSound_UnloadInGame_Original)();

inline injector::hook_back<bool(__thiscall*)(void* EAXSound)> hb_EAXSound_IsAudioModeAvailable;
void EAXSound_IsAudioModeAvailableCodeCave();
void SetComposedMusic(bool On);
inline injector::hook_back<void(__thiscall*)(void* EAXSound, float DeltaTime)> hb_EAXSound_Update;
void __fastcall EAXSound_Update_Hook(void* EAXSound, void*, float DeltaTime);
void __fastcall EAXSound_StartNewGamePlay_Trace(void* Sound, void*);
extern int(__thiscall* EAXSound_UnloadFrontEndSoundBanks_Original)(void*);
inline int(__thiscall* EAXSound_PlayUISoundFX)(void* EAXSound, int Trigger) = (int(__thiscall*)(void*, int))ADDR(0x4CBDA0); // eMenuSoundTriggers (0x501DC0)
inline injector::hook_back<decltype(EAXSound_PlayUISoundFX)> hb_EAXSound_PlayUISoundFX;
int __fastcall EAXSound_PlayUISoundFX_Hook(void* EAXSound, void*, int Trigger);
extern void(__thiscall* EAXSound_InitFrontend_Original)(void*, int, int);
void __fastcall EAXSound_InitFrontend_Trace(void* Sound, void*, int Callback, int Param);
extern void(__thiscall* EAXSound_InitInGame_Original)(void*, int, int);
void __fastcall EAXSound_InitInGame_Trace(void* Sound, void*, int Callback, int Param);
int __fastcall EAXSound_UnloadFrontEndSoundBanks_Trace(void* Sound, void*);
extern int(__thiscall* EAXSound_UnloadInGameSoundBanks_Original)(void*);
int __fastcall EAXSound_UnloadInGameSoundBanks_Trace(void* Sound, void*);
void __cdecl EAXSound_UnloadInGame_Trace();

extern int BaseNotifySoundPlayed;

const char* GetFESoundName(int Trigger);

extern bool InBaseNotifySound;
