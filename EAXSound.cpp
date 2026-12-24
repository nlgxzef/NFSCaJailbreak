#include "stdafx.h"
#include "CodeCaves.h"
#include "EAXSound.h"
#include "GRaceStatus.h"
#include "Interfaces.h"
#include "GlobalVariables.h"
#include "Settings.h"
#include "DebugLog.h"
#include "VideoSettings.h"
#include "DALIDs.h"
#include "FEngHud.h"
#include "ScreenPrintf.h"
#include "WidescreenHUD.h"
#include "Attrib.h"
#include "CameraMover.h"

// eMenuSoundTriggers names (PS3 GetFESoundName; PC and arcade EAXSound::PlayUISoundFX check the same id ranges)
static const struct { int ID; const char* Name; } FESoundNames[] =
{
	{ -1, "UISND_NONE" },
	{ 0, "UISND_COMMON_UP_AND_DOWN" },
	{ 1, "UISND_COMMON_LEFT_AND_RIGHT" },
	{ 2, "UISND_COMMON_SCROLL_LEFT" },
	{ 3, "UISND_COMMON_SCROLL_RIGHT" },
	{ 4, "UISND_COMMON_SELECT" },
	{ 5, "UISND_COMMON_BACK" },
	{ 6, "UISND_COMMON_LEFT_AND_RIGHT_TRIGGER" },
	{ 7, "UISND_COMMON_WRONG" },
	{ 8, "UISND_COMMON_TRANSITION_IN" },
	{ 9, "UISND_COMMON_TRANSITION_OUT" },
	{ 10, "UISND_COMMON_DLGBOX_IN" },
	{ 11, "UISND_COMMON_DLGBOX_OUT" },
	{ 12, "UISND_COMMON_GLINT" },
	{ 13, "UISND_COMMON_LIGHT_FLARE" },
	{ 14, "UISND_COMMON_GENERIC_FADE_IN" },
	{ 15, "UISND_COMMON_GENERIC_FADE_OUT" },
	{ 16, "UISND_COMMON_MAP_Outline_Yellow" },
	{ 17, "UISND_COMMON_MAP_AREA_CHANGE" },
	{ 18, "UISND_COMMON_MAP_AREA_GLOW" },
	{ 19, "UISND_COMMON_MAP_STAR_APPEAR" },
	{ 20, "UISND_COMMON_TEXT_DRAW" },
	{ 21, "UISND_COMMON_MAP_ZOOM_IN" },
	{ 22, "UISND_COMMON_MAP_ZOOM_OUT" },
	{ 23, "UISND_COMMON_MAP_LOGO_STOMP" },
	{ 24, "UISND_ENTER_TRIGGER" },
	{ 27, "UISND_COMMON_UNLOCK" },
	{ 28, "UISND_COMMON_END_OF_LIST" },
	{ 29, "UISND_COMMON_MAP_STAR_SELECT" },
	{ 30, "UISND_COMMON_KBCURSOR_UPDOWN" },
	{ 31, "UISND_COMMON_KBCURSOR_LEFTRIGHT" },
	{ 32, "UISND_COMMON_SAFEH_MARK_SPIN_COIN" },
	{ 33, "UISND_COMMON_PIP_ENTER" },
	{ 34, "UISND_COMMON_PIP_EXIT" },
	{ 42, "UISND_COMMON_TEXTDRAW_STOP" },
	{ 43, "UISND_COMMON_CREW_BAR_FULL" },
	{ 44, "UISND_COMMON_CREW_ACTIVATION" },
	{ 45, "UISND_COMMON_CREW_DISENGAGE" },
	{ 46, "UISND_COMMON_CREW_UNAVAILABLE" },
	{ 47, "UISND_COMMON_SMS_MESSAGE_RECIEVE" },
	{ 48, "UISND_DEMO_CONTROL_TRACK_GLOW" },
	{ 49, "UISND_DEMO_CONTROL_TRACK_ALL" },
	{ 200, "UISND_MAIN_UP_AND_DOWN" },
	{ 201, "UISND_MAIN_LEFT_AND_RIGHT" },
	{ 202, "UISND_MAIN_SCROLL_LEFT" },
	{ 203, "UISND_MAIN_SCROLL_RIGHT" },
	{ 204, "UISND_MAIN_SELECT" },
	{ 205, "UISND_MAIN_BACK" },
	{ 206, "UISND_MAIN_LEFT_AND_RIGHT_TRIGGER" },
	{ 207, "UISND_MAIN_WRONG" },
	{ 208, "UISND_MAIN_TRANSITION_IN" },
	{ 209, "UISND_MAIN_TRANSITION_OUT" },
	{ 210, "UISND_MAIN_DLGBOX_IN" },
	{ 211, "UISND_MAIN_DLGBOX_OUT" },
	{ 212, "UISND_MAIN_GLINT" },
	{ 213, "UISND_MAIN_LIGHT_FLARE" },
	{ 214, "UISND_MAIN_GENERIC_FADE_IN" },
	{ 215, "UISND_MAIN_GENERIC_FADE_OUT" },
	{ 216, "UISND_MAIN_MAP_Outline_Yellow" },
	{ 217, "UISND_MAIN_MAP_AREA_CHANGE" },
	{ 218, "UISND_MAIN_MAP_AREA_GLOW" },
	{ 219, "UISND_MAIN_MAP_STAR_APPEAR" },
	{ 220, "UISND_MAIN_TEXT_DRAW" },
	{ 221, "UISND_MAIN_MAP_ZOOM_IN" },
	{ 222, "UISND_MAIN_MAP_ZOOM_OUT" },
	{ 223, "UISND_MAIN_MAP_LOGO_STOMP" },
	{ 224, "UISND_UGNEW_KBTYPE" },
	{ 225, "UISND_UGNEW_ENTER" },
	{ 226, "UISND_UGNEW_DELETE" },
	{ 227, "UISND_MAIN_UNLOCK" },
	{ 228, "UISND_MAIN_END_OF_LIST" },
	{ 229, "UISND_MAIN_MAP_STAR_SELECT" },
	{ 230, "UISND_MAIN_KBCURSOR_UPDOWN" },
	{ 231, "UISND_MAIN_KBCURSOR_LEFTRIGHT" },
	{ 232, "UISND_MAIN_SAFEH_MARK_SPIN_COIN" },
	{ 300, "UISND_CARSEL_BASSLOOP_RESERVED00" },
	{ 301, "UISND_CARSEL_BASSLOOP_RESERVED01" },
	{ 302, "UISND_CARSEL_CAMROTATE" },
	{ 303, "UISND_CARSEL_CAMROTATE_RESERVED00" },
	{ 304, "UISND_CARSEL_CAMROTATE_RESERVED01" },
	{ 305, "UISND_LIGHT_TRACER" },
	{ 306, "UISND_MAIN_CUST_INST_PAINT" },
	{ 307, "UISND_MAIN_CUST_PAINT_COLOUR_LEFT" },
	{ 308, "UISND_MAIN_CUST_PAINT_COLOUR_RIGHT" },
	{ 309, "UISND_MAIN_CUST_PAINT_COLOUR_UP" },
	{ 310, "UISND_MAIN_CUST_PAINT_COLOUR_DOWN" },
	{ 311, "UISND_MAIN_CUST_VINYL_INSTALL" },
	{ 312, "UISND_TAKE_ALL_MAP" },
	{ 316, "UISND_CUST_INST_EXHAUST" },
	{ 317, "UISND_CUST_INST_GENERIC" },
	{ 318, "UISND_CUST_INST_TURBO" },
	{ 319, "UISND_CUST_INST_NOS" },
	{ 320, "UISND_CUST_INST_TRANSMISSION" },
	{ 321, "UISND_CUST_INST_TIRES" },
	{ 322, "UISND_EA_MSGR_OPEN" },
	{ 323, "UISND_EA_MSGR_LOGOFF" },
	{ 324, "UISND_EA_MSGR_CHAT_REQ" },
	{ 325, "UISND_EA_MSGR_MAIL_RECEIVE" },
	{ 326, "UISND_EA_MSGR_CHALLENGE_REQ" },
	{ 327, "UISND_MAIN_MENU" },
	{ 328, "UISND_MAIN_SUB" },
	{ 328, "UISND_BUSTED_SCREEN" },
	{ 329, "UISND_IMPOUNDED" },
	{ 330, "UISND_RAPSHEET_LOGIN" },
	{ 331, "UISND_RAPSHEET_LOGIN2" },
	{ 332, "UISND_RAPSHEET_MAIN" },
	{ 333, "UISND_RAPSHEET_SUMMARY" },
	{ 334, "UISND_RAPSHEET_VEHICLE" },
	{ 335, "UISND_RAPSHEET_SELECT" },
	{ 336, "UISND_RAPSHEET_BACKUP" },
	{ 337, "UISND_RAPSHEET_MOVE_BAR_UP" },
	{ 338, "UISND_RAPSHEET_MOVE_BAR_DOWN" },
	{ 339, "UISND_RAPSHEET_CTS" },
	{ 340, "UISND_RAPSHEET_INFRAC" },
	{ 341, "UISND_RAPSHEET_PD" },
	{ 342, "UISND_RAPSHEET_RANKINGS" },
	{ 343, "UISND_RAPSHEET_RANKING_DETAIL" },
	{ 344, "UISND_RAPSHEET_TEP" },
	{ 345, "UISND_RAPSHEET_EXIT" },
	{ 346, "UISND_MAIN_MENU_ENTER" },
	{ 347, "UISND_MAIN_MENU_EXIT" },
	{ 348, "UISND_MAIN_SUB_ENTER" },
	{ 349, "UISND_MAIN_SUB_EXIT" },
	{ 350, "UISND_MC_MAIN_ENTER" },
	{ 351, "UISND_BLACKLIST_ENTER" },
	{ 352, "UISND_BLACKLIST_EXIT" },
	{ 353, "UISND_BIO_ENTER" },
	{ 354, "UISND_BIO_EXIT" },
	{ 355, "UISND_BIO_TO_RIVALCAR_EXIT" },
	{ 356, "UISND_CUST_MAIN_ENTER" },
	{ 357, "UISND_CUST_ENTER" },
	{ 358, "UISND_CUST_EXIT" },
	{ 359, "UISND_SHOWCASE_ENTER" },
	{ 360, "UISND_SHOWCASE_EXIT" },
	{ 361, "UISND_QUICKRACE_BRIEF_ENTER" },
	{ 362, "UISND_QUICK_GAMBLE_BLIP" },
	{ 363, "UISND_RACESHEET_ENTER" },
	{ 364, "UISND_RACESHEET_EXIT" },
	{ 365, "UISND_TRACK_SELECT_ENTER" },
	{ 366, "UISND_QUICK_BRIEF_EXIT" },
	{ 367, "UISND_QUICK_RACE_CAR_ON" },
	{ 368, "UISND_CAR_SEL_TO_SHOWCASE" },
	{ 369, "UISND_CHAL_SER_ENTER" },
	{ 370, "UISND_CAR_SELECT_ENTER" },
	{ 371, "UISND_SAFEH_MARK_CONGRATS_OFF" },
	{ 372, "UISND_RANDOMIZE_BUTTON" },
	{ 373, "UISND_SAFEH_MARK_ENTER" },
	{ 375, "UISND_CHAL_SER_EXIT" },
	{ 376, "UISND_MAP_REPOSITION" },
	{ 377, "UISND_OPTION_MENU_ENTER" },
	{ 378, "UISND_OPTION_MENU_EXIT" },
	{ 379, "UISND_RIVAL_BIO_OFF" },
	{ 380, "UISND_BIO_ENTER2" },
	{ 381, "UISND_RIV_BIO_CLOUD_ON" },
	{ 382, "UISND_RIV_BIO_LOGO_FLY_IN" },
	{ 400, "UISND_COMMON_DRIFT_NICE" },
	{ 400, "UISND_COMMON_DRIFT_GOOD" },
	{ 401, "UISND_COMMON_DRIFT_AWESOME" },
	{ 401, "UISND_COMMON_DRIFT_AMAZING" },
	{ 401, "UISND_COMMON_DRIFT_GREAT" },
	{ 402, "UISND_COMMON_DRIFT_OUTRAGEOUS" },
	{ 403, "UISND_COMMON_DRIFT_MULTIPLIER" },
	{ 404, "UISND_COMMON_DRIFT_DRIFT_ENDED" },
	{ 405, "UISND_COMMON_DRIFT_PERFECT_ENTRY" },
};

// The sound a menu screen asked for in MenuScreen::BaseNotifySound (-1 = none played)
bool InBaseNotifySound;

const char* GetFESoundName(int Trigger)
{
	for (auto& Sound : FESoundNames)
	{
		if (Sound.ID == Trigger) return Sound.Name;
	}
	return "UISND_UNKNOWN";
}

int BaseNotifySoundPlayed;
#include <cmath>

// 0x4D2E10 (EAXSound: is audio mode (stereo/surround) selectable)
// GVR audio driver doesn't create the object at EAXSound+0x74, so return false instead of crashing in audio options.
void __declspec(naked) EAXSound_IsAudioModeAvailableCodeCave()
{
	_asm
	{
		mov eax, dword ptr ds : [ecx + 0x74]
		test eax, eax
		jz returnfalse
		mov al, byte ptr ds : [eax + 0x64]
		retn

		returnfalse :
			xor al, al
			retn
	}
}

// --- Composed Music option ---
static int ComposedMusic = -1; // -1 = not loaded yet

bool GetComposedMusic()
{
	if (ComposedMusic < 0)
	{
		int Value;
		ComposedMusic = LoadStoredSetting(COMPOSED_MUSIC_SECTION, COMPOSED_MUSIC_NAME, &Value) ? Value != 0 : 1; // PC's music by default
	}
	return ComposedMusic != 0;
}

void SetComposedMusic(bool On)
{
	ComposedMusic = On;
	SaveStoredSetting(COMPOSED_MUSIC_SECTION, COMPOSED_MUSIC_NAME, On);
}

// Diagnostic (temporary): logs the first update a vehicle's position or speed isn't finite, with its last good values, and when it recovers.
// Runs before EAXSound::Update, which crashed on it in the same main loop pass (the old player-only watch after the frame never saw it).
static void VehicleNaNWatch(float DeltaTime)
{
	struct Watched { IVehicle* Vehicle; bool Bad; float Position[3]; float Speed; };
	static Watched List[32];
	static unsigned int Update = 0;
	Update++;
	if (!isfinite(DeltaTime))
	{
		static bool Logged = false;
		if (!Logged) DebugLog("NaN watch: EAXSound::Update time step %f at update %u", DeltaTime, Update);
		Logged = true;
	}

	IVehicle** Vehicles = GetVehicleList(VEHICLE_ALL).Vehicles;
	unsigned int Count = GetVehicleList(VEHICLE_ALL).Count;
	for (unsigned int i = 0; i < Count && i < 32; i++)
	{
		IVehicle* Vehicle = Vehicles[i];
		Watched& Entry = List[i];
		if (Entry.Vehicle != Vehicle)
		{
			Entry = {};
			Entry.Vehicle = Vehicle;
		}
		ISimable* Simable = Vehicle ? Vehicle->GetSimable() : nullptr;
		float* Position = Simable ? Simable->GetPosition() : nullptr;
		if (!Position) continue;

		float Speed = Vehicle->GetSpeed();
		bool Bad = !isfinite(Position[0]) || !isfinite(Position[1]) || !isfinite(Position[2]) || !isfinite(Speed);
		if (Bad && !Entry.Bad)
		{
			const char* Name = Vehicle->GetVehicleName();
			DebugLog("NaN watch: vehicle %u %s (driver class %d, %s) non-finite at update %u (dt %f, NOS %d, finished %d): position (%f, %f, %f), speed %f. Last good: position (%.1f, %.1f, %.1f), speed %.1f",
				i, Name ? Name : "?", (int)Vehicle->GetDriverClass(), Simable->IsPlayer() ? "player" : "not player", Update, DeltaTime, *(bool*)_GvrPlayerUsingNos, ((bool(__cdecl*)())GVR_ISPLAYERFINISHED)(),
				Position[0], Position[1], Position[2], Speed, Entry.Position[0], Entry.Position[1], Entry.Position[2], Entry.Speed);
		}
		else if (!Bad && Entry.Bad)
			DebugLog("NaN watch: vehicle %u finite again at update %u: position (%.1f, %.1f, %.1f), speed %.1f", i, Update, Position[0], Position[1], Position[2], Speed);
		Entry.Bad = Bad;
		if (Bad) continue;
		memcpy(Entry.Position, Position, sizeof(Entry.Position));
		Entry.Speed = Speed;
	}
}

// 0x653115 (main loop): EAXSound::Update, after the NaN watch
void __fastcall EAXSound_Update_Hook(void* EAXSound, void*, float DeltaTime)
{
	if (DebugLogEnabled) VehicleNaNWatch(DeltaTime);
	hb_EAXSound_Update.fun(EAXSound, DeltaTime);
}

// 0x4D1BB1 ([Fixes] PositionalAudioNaNFix): a NaN from a NaN car becomes 0 (straight ahead) instead of an index far outside the table
short __cdecl EAXSound_PanAngle_Hook(float Value)
{
	if (!isfinite(Value))
	{
		static bool Logged = false;
		if (!Logged) DebugLog("PositionalAudioNaNFix: a sound's pan angle got %f (a NaN position), 0 used", Value);
		Logged = true;
		Value = 0.0f;
	}
	return hb_EAXSound_PanAngle.fun(Value);
}

// TEMPORARY: sound loading and unloading steps
void(__thiscall* EAXSound_StartNewGamePlay_Original)(void*) = nullptr;
void(__thiscall* EAXSound_InitInGame_Original)(void*, int, int) = nullptr;
void(__thiscall* EAXSound_InitFrontend_Original)(void*, int, int) = nullptr;
void(__cdecl* EAXSound_UnloadInGame_Original)() = nullptr;
int(__thiscall* EAXSound_UnloadInGameSoundBanks_Original)(void*) = nullptr;
int(__thiscall* EAXSound_UnloadFrontEndSoundBanks_Original)(void*) = nullptr;

void __fastcall EAXSound_StartNewGamePlay_Trace(void* Sound, void*)
{
	DebugLog("AudioTrace: StartNewGamePlay from %08X", (DWORD)_ReturnAddress());
	EAXSound_StartNewGamePlay_Original(Sound);
	DebugLog("AudioTrace: StartNewGamePlay done");
}

void __fastcall EAXSound_InitInGame_Trace(void* Sound, void*, int Callback, int Param)
{
	DebugLog("AudioTrace: InitInGame");
	DebugLog_AudioPool("at InitInGame");
	EAXSound_InitInGame_Original(Sound, Callback, Param);
	DebugLog("AudioTrace: InitInGame done");
}

void __fastcall EAXSound_InitFrontend_Trace(void* Sound, void*, int Callback, int Param)
{
	DebugLog("AudioTrace: InitFrontend");
	DebugLog_AudioPool("at InitFrontend");
	EAXSound_InitFrontend_Original(Sound, Callback, Param);
	DebugLog("AudioTrace: InitFrontend done");
}

void __cdecl EAXSound_UnloadInGame_Trace()
{
	DebugLog("AudioTrace: UnloadInGame");
	EAXSound_UnloadInGame_Original();
	DebugLog_AudioState("after UnloadInGame");
}

int __fastcall EAXSound_UnloadInGameSoundBanks_Trace(void* Sound, void*)
{
	DebugLog("AudioTrace: UnLoadInGameSoundBanks");
	int Result = EAXSound_UnloadInGameSoundBanks_Original(Sound);
	DebugLog("AudioTrace: UnLoadInGameSoundBanks done");
	return Result;
}

int __fastcall EAXSound_UnloadFrontEndSoundBanks_Trace(void* Sound, void*)
{
	DebugLog("AudioTrace: UnloadFrontEndSoundBanks");
	int Result = EAXSound_UnloadFrontEndSoundBanks_Original(Sound);
	DebugLog("AudioTrace: UnloadFrontEndSoundBanks done");
	return Result;
}

// EAXSound::PlayUISoundFX calls: PS3 prints the last two menu sounds
int __fastcall EAXSound_PlayUISoundFX_Hook(void* EAXSound, void*, int Trigger)
{
	static char PrevSoundFile[50] = ""; // PS3: prevSoundFile
	if (InBaseNotifySound) BaseNotifySoundPlayed = Trigger;
	if (DoScreenPrintf && ScreenPrintfFESounds)
	{
		const char* Sound = GetFESoundName(Trigger);
		ScreenPrintf(-300, -100, 15.0f, "Prev FE Sound Played: %s", PrevSoundFile);
		ScreenPrintf(-300, -85, 15.0f, "FE Sound Played: %s", Sound);
		strncpy_s(PrevSoundFile, Sound, _TRUNCATE);
	}
	return hb_EAXSound_PlayUISoundFX.fun(EAXSound, Trigger);
}
