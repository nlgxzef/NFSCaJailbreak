#pragma once

#include "DALIDs.h"
#include "InGameFunctions.h"
#include "GRaceParameters.h"
#include "FEObject.h"
#include "PatchToggle.h"
#include "FEManager.h"
#include "PresetCar.h"
#include "Defines.h"
#include "FEChallengeStateManager.h"
#include "FEStateManager.h"
#include "JailbreakStuff.h"
#include "RaceStarter.h"
#include "Settings.h"

// Arcade Career: GVR's career events (GvrTuning\CarbonCareer.txt) as a main menu mode, shown in the Challenge Series screen.
// 4 areas x 5 stages x 5 races, played in Year 1 and Year 2 (same events, CAREER_2 names and REWARD2 bosses).

#define ARCADECAREER_AREAS 4
#define ARCADECAREER_STAGES 5
#define ARCADECAREER_RACES 5
#define ARCADECAREER_EVENTS (ARCADECAREER_AREAS * ARCADECAREER_STAGES * ARCADECAREER_RACES)
#define ARCADECAREER_YEARS 2

#define ARCADECAREER_MENU_OPTION 11 // Main menu option ID (the game uses 0-10)
#define ARCADECAREER_EVENT_HASH 0xAC0A0000 // Event hashes in the list: this | Year << 8 | Event index

enum ArcadeCareerGoal
{
	ARCADECAREER_GOAL_WIN,
	ARCADECAREER_GOAL_TIME,
	ARCADECAREER_GOAL_POINTS,
};

struct ArcadeCareerEvent
{
	bool Valid;
	int Area; // 0 Muscle, 1 Import, 2 Exotic, 3 Extreme
	int Stage; // 0-4
	int Race; // 0-4
	char Track[16]; // GVR race event ID (ct.5.3)
	int Laps;
	int Goal; // ArcadeCareerGoal
	int Target; // Seconds or points
	int NumAI;
	char AIList[64];
	int Traffic; // 0 None, 1 Light, 2 Medium, 3 Heavy
	bool Rain;
	char Reward[ARCADECAREER_YEARS][64];
	Hash NameHash[ARCADECAREER_YEARS]; // GVR_AC_<AREA>_<STAGE>_<RACE>_Y<YEAR>, the txt's CAREER_1/CAREER_2 name as fallback
};

struct ArrayDatum
{
	void* vtable;
	BYTE Node[8]; // bTNode<ArrayDatum>
	Hash hash;
	unsigned int desc;
	bool enabled;
	bool greyedOut;
	bool locked;
	bool checked;
};

struct ChallengeDatum : ArrayDatum
{
	Hash m_eventHash;
};

struct ArrayScroller
{
	void* vtable;
	bool bShouldPlaySound;
	BYTE slots[8]; // bTList<ArraySlot>
	BYTE data[8]; // bTList<ArrayDatum>
	ArrayDatum* currentDatum;
	int startDatum;
};

static_assert(offsetof(ChallengeDatum, checked) == 0x17);
static_assert(offsetof(ChallengeDatum, m_eventHash) == 0x18);
static_assert(offsetof(ArrayScroller, currentDatum) == 0x18);

// FeChallengeSeries.fng objects
#define FEOBJECT_CHALLENGE_TYPE 0x54A090CE // GROUP_CHALLENGE: solo/crew challenge -> stage
#define FEOBJECT_MEDAL_NAME 0xE073E088 // MEDAL and MEDAL_SHADOW group (GOLD/SILVER/BRONZE scripts) -> car type
#define FEOBJECT_MEDAL_TEXT 0x03433642 // MEDAL
#define FEOBJECT_MEDAL_TEXT_SHADOW 0x7D77C487 // MEDAL_SHADOW
#define FEOBJECT_MEDAL_ICONS 0xE193A2EC // Medal and stars images
#define FEOBJECT_REWARD_LINES 0x375F731B // Reward header and value
#define FEOBJECT_REWARD_HEADER 0x122DBE50 // GROUP_REWARD -> status
#define FEOBJECT_CAR 0x489C99E2 // Car line (DAL 16015)
#define FEOBJECT_REWARD_VALUE 0x489C99E3 // GROUP_DYNAMIC_4 -> not completed, time or score
#define FEOBJECT_TILE_ARROWS_1 0x9AB9DEE7 // ARROW_GROUP1: bronze -> silver arrows
#define FEOBJECT_TILE_ARROWS_2 0x9AB9DEE8 // ARROW_GROUP2: silver -> gold arrows
#define FEOBJECT_GROUP_LOCK_1 0x04D8F424 // GROUP_LOCK_n: the tiles' locks
#define FEOBJECT_GROUP_LOCK_4 0x04D8F427
#define FEOBJECT_TILE_FRAMES 12 // FRAME_1 - FRAME_12, bronze/silver/gold colors
#define FECOLOR_INFO_OUTLINE { 0x46, 0x46, 0x1E, 0xFF } // The info panel's outline (0xFF1E4646)
#define FECOLOR_COMPLETED_STAR { 0xF0, 0xFF, 0x80, 0xFF } // Completed tiles' check mark star: the Time/Score value text color (0xFF80FFF0, GROUP_DYNAMIC_4)
#define FECOLOR_COMPLETED_CELL_ALPHA 0xC8 // CELL_1_n COMPLETE script alpha
#define TEXTURE_STARS_SILVER 0x99A39F60 // STARS_SILVER (Stars_Silver.tga): one star texture for every check mark (the FNG has bronze, silver and gold ones per column)
#define FESCRIPT_COMPLETE 0xDB66C398 // CELL_1_n: completed tile background (tier color)
#define FESCRIPT_SHOW 0x001CA7C0 // CHECK_MARK_n: checked
#define FETRACK_COLOR (offsetof(FEObjData, Col) / 4)
#define FEOBJECT_CAR_LINE 0x224CF4EC // Car line: GROUP_CAR header and GROUP_DYNAMIC_3 (FEOBJECT_CAR)
#define FEOBJECT_CAR_LINE_BACKGROUND 0x9FDE7E5D // MAP_UNDERLAY_ARROW3: the car line's background stripe
inline void(__cdecl* FEImage_SetTextureHash)(FEObject* Image, Hash TextureHash) = (void(__cdecl*)(FEObject*, Hash))ADDR(0x5211E0);
#define LANGHASH_STAGE 0xEAE3819D // "Stage %d"
#define LANGHASH_COMPLETED 0x02C87BD3 // "Completed"
#define LANGHASH_TIME 0x34F3C8DD // "Time"
#define LANGHASH_SCORE 0x5CE99E86 // "Score"

// Year 1/2 sub menu (FeMainMenu_Sub.fng) in the Challenge Series state manager
#define ARCADECAREER_STATE_YEARS 100 // FEChallengeStateManager state of the Year sub menu (the game's states are 0-13)
#define ARCADECAREER_STATE_YEARLOCKED 101 // FEChallengeStateManager state of the "Year 2 is locked" dialog over the Year sub menu
#define ARCADECAREER_STATE_CARSELECT 102 // FEChallengeStateManager state while its car select child runs (CarSelection), HandleChildFlowDone gets its exit point there
#define ARCADECAREER_GAMEMODE_YEARS 100 // FEStateManager::HandleIsGameMode mode the FeMainMenu_Sub factory checks for the Year sub menu
#define FEOBJECT_SUBMENU_TITLE 0xB71B576D // FeMainMenu_Sub.fng TITLE
#define _FeMainMenuSubScreenName ADDR(0x8BAA84) // "FeMainMenu_Sub.fng"
#define _ChallengeSeriesScreenName ADDR(0x9D3640) // const char* "FeChallengeSeries.fng"
#define _FeMainMenuSub_Factory ADDR(0x9D07D4) // Screen factory of FeMainMenu_Sub.fng
#define _FeMainMenuSub_Mode2_vtable ADDR(0x8C7E9C) // FeMainMenu_Sub class (size 0x164); its subclasses only differ by the options their constructors add
#define FEMAINMENUSUB_SIZE 0x164
#define FECHALLENGESTATE_STARTRACE 13 // HandleStateChange (0x5A5C70): RaceStarter::StartRace(mRaceHash, 17), after the transmission dialog (12)
#define CARSELECT_EXIT_ACCEPTED 6 // FECarSelectStateManager exit point: car accepted (mode 1 sets DAL_FEVEHICLE_QUICK_RACE_CAR_HANDLE and asks for the transmission first)
#define CARSELECT_MODE_RACE 1 // FECarSelectStateManager mode of quick race's car select

// Locked year dialog
#define LANGHASH_COMPLETE_TO_UNLOCK 0x37872F52 // "Complete %s %s to unlock this challenge."
#define _FEIconOption_vtable ADDR(0x8BC020) // FEIconOption (12 slots)
#define FEICONOPTION_VTABLE_SLOTS 12
#define FEICONOPTION_REACT 2 // IconOption::React(pkg, msg, obj, param1, param2): selects the option on accept, only when it's enabled
#define FEMESSAGE_ACCEPT 0x0C407210 // FE message IconOption::React selects on
#define PAD_BUTTON_PRESSED 14 // FEStateManager::ePadButton React passes
inline void(__cdecl* FEDialogScreen_ShowOk)(const char* Message) = (void(__cdecl*)(const char*))ADDR(0x574350); // FeDialog.fng with an OK button

inline void*(__thiscall* IconScrollerMenu_Construct)(void* Screen, void* ConstructData, const int* Width, const float* Spacing) = (void*(__thiscall*)(void*, void*, const int*, const float*))ADDR(0x562C30);
inline bool(__cdecl* FEngIsMouseActive)(const char* PackageName) = (bool(__cdecl*)(const char*))ADDR(0x5213E0); // Argument of the screen's vtable +0xC after AddOptions

inline void(__cdecl* FEngSetLanguageHash)(const char* PackageName, Hash Object, Hash LanguageHash) = (void(__cdecl*)(const char*, Hash, Hash))ADDR(0x5497D0);

inline PresetCar*(__cdecl* FindFEPresetCar)(Hash PresetNameHash) = (PresetCar*(__cdecl*)(Hash))ADDR(0x74E470);

// Game functions and data
inline void(__cdecl* GvrLoadCarbonCareer)() = (void(__cdecl*)())ADDR(0x5D54A0); // GvrTuning\CarbonCareer.txt -> GVR's career table
inline Hash(__cdecl* GRaceEventIDToKey)(const char* EventID) = (Hash(__cdecl*)(const char*))ADDR(0x44E4E0);
inline void(__thiscall* GRaceCustom_SetNumLaps)(GRaceParameters* CustomRace, int NumLaps) = (void(__thiscall*)(GRaceParameters*, int))ADDR(0x5E01F0);
inline void(__thiscall* GRaceCustom_SetTrafficDensity)(GRaceParameters* CustomRace, int Density) = (void(__thiscall*)(GRaceParameters*, int))ADDR(0x5E0240); // 0-100
inline void(__thiscall* GRaceCustom_SetDifficulty)(GRaceParameters* CustomRace, int Difficulty) = (void(__thiscall*)(GRaceParameters*, int))ADDR(0x5E0350); // GRace::Difficulty: 0 easy, 1 medium, 2 hard
inline void(__thiscall* GRaceCustom_SetCatchUp)(GRaceParameters* CustomRace, bool CatchUp) = (void(__thiscall*)(GRaceParameters*, bool))ADDR(0x5E03E0);
inline void(__thiscall* GRaceCustom_SetNumOpponents)(GRaceParameters* CustomRace, int NumOpponents) = (void(__thiscall*)(GRaceParameters*, int))ADDR(0x7F9B80);
inline void*(__thiscall* FEIconOption_Construct)(void* Option, Hash Name, int ID, bool* Enabled, bool* Arg4) = (void*(__thiscall*)(void*, Hash, int, bool*, bool*))ADDR(0x531000);
inline void(__thiscall* IconScroller_AddOption)(void* Scroller, void* Option) = (void(__thiscall*)(void*, void*))ADDR(0x55A400);
inline int(__thiscall* MainStateManager_HandleOptionSelected)(void* StateManager, int Option, int Button) = (int(__thiscall*)(void*, int, int))ADDR(0x5C7920);
inline bool(__thiscall* DALChallenge_GetInt)(void* DAL, int ValueID, int* Value, int Arg1, int Arg2, int Arg3) = (bool(__thiscall*)(void*, int, int*, int, int, int))ADDR(0x499B50);
inline bool(__thiscall* DALChallenge_GetFloat)(void* DAL, int ValueID, float* Value, int Arg1, int Arg2, int Arg3) = (bool(__thiscall*)(void*, int, float*, int, int, int))ADDR(0x48DF20);
inline bool(__thiscall* DALChallenge_GetString)(void* DAL, int ValueID, char* Buffer, int BufferSize, int Arg1, int Arg2, int Arg3) = (bool(__thiscall*)(void*, int, char*, int, int, int, int))ADDR(0x499D70);
inline void*(__cdecl* GetPlayerRacer)(int Arg) = (void*(__cdecl*)(int))ADDR(0x41F330); // Used by GVR's career goal check (sub_5E5B20)

#define _GvrCareerMode ADDR(0xA0C11C) // bool: GVR career race (-career)
#define _GvrCareerArea ADDR(0xA0C10C) // int
#define _GvrCareerYear ADDR(0xA0C124) // int, 1 or 2
#define _GvrCareerStage ADDR(0xA0C318) // int, 0-4
#define _GvrCareerRace ADDR(0xA0C32C) // int, 0-4
#define _GvrRaceName ADDR(0x9D6518) // const char*, -race / -career event ID
#define _GvrCachedRaceName ADDR(0xA1E9C8) // const char*, GVR's race name (sub_5CF9B0) keeps the last one it built: after an Arcade Career race, free roam still got that race's name (GVR preloaded its sections on every load, the road under a later career race was missing)
#define GVRSECTIONLIST_UPDATE_CALL ADDR(0x736EC3) // RegionLoader unload: GvrUpdateCalculatedSectionList writes the sections driven since the last preload into PreloadSections.bin
#define GVRSECTIONLIST_RACEHASH 0x978 // bStringHash of the race name the list was preloaded for (GvrPreloadCalculatedSectionList 0x732390)
inline void(__thiscall* GvrSectionList_Update)(void* SectionList) = (void(__thiscall*)(void*))ADDR(0x736AB0);
inline const char*(__cdecl* GVR_GetRaceName)() = (const char*(__cdecl*)())ADDR(0x5CF9B0);
void __fastcall GvrSectionList_Update_Hook(void* SectionList);
#define _GvrCareerArg ADDR(0xB483B7) // bool: -career on the command line. GVR's race name (checkpoint group, triggers, lap handling) reads its career table only when it's set.
#define _GvrRaceTime_Limit ADDR(0xA0C310) // int, seconds
#define MEMCARD_PROFILE_PREFIX 0x193548EC // Language string the profile folder and file names start with ("A"), MemcardManager::GetSaveTypePrefix (0x52C7A0)
#define _GvrBannerModel ADDR(0xA1E734) // GVR checkpoint banner model (sub_5DD160 keeps the first banner's, never cleared): GVR ran one race per boot, a later Arcade Career race read the freed model of an earlier track and crashed (0x5DD403)
#define _GvrBannerAnim ADDR(0xA1E738) // int, banner animation the model plays (sub_5D0140: 1 start, 2 checkpoint, 3 finish), set with the model
#define GVR_NO_CHECKPOINTS_TIME 666 // GvrCheckpoints_SetupTrack's race time when it finds no checkpoint group (checkpoints off)
#define _FeChallengeSeries ADDR(0xA0BA3C) // FeChallengeSeries::sInstance
#define FEMESSAGE_PAD_LTRIGGER 0x5073EF13
#define FEMESSAGE_PAD_RTRIGGER 0xD9FEEC59
#define FEOBJECT_TITLE 0x03C458C1 // FeChallengeSeries.fng
#define LANGHASH_CHALLENGE_LOCKED 931606354 // "Complete %s %s to unlock this challenge."

namespace ArcadeCareer
{
	extern bool Active; // Arcade Career picked in the main menu (the Challenge Series screen lists its events)
	extern int Year; // Page, 0 or 1

	void Init();
	bool IsEventHash(Hash EventHash);
	bool IsRaceActive(); // An Arcade Career race is being played (its rules are applied)
	int GetCarOverrideMode(); // DisableCarOverrideIni for the race: [ArcadeCareer]'s in Arcade Career races, [GvrTuning]'s otherwise
	bool UsesGVRTimer(); // An Arcade Career race on GVR's race logic with its checkpoints: GVR's timer counts down (GvrRaceTimer_Update 0x5E99D0)
	float GetGVRTimeLeft();
	int GetPointsTarget(); // The points goal of the Arcade Career race being played, 0 when it has none
	bool TakeAutosaveRequest(); // The last race changed the progress (once) // GvrRaceTime_Limit (with the checkpoint awards) minus the race time, as GVR's timer, without rounding to seconds
	void OnRefreshHeader(ArrayScroller* Scroller);
	void OnCheckpointsSetup(); // After GVR's checkpoint setup: PC race logic when it found no checkpoints
	int GetCheckpointLaps();
	void ResetCheckpointLaps(); // Laps of GVR's checkpoint data (GvrCheckpointData.hoo) for this Arcade Career circuit, 0 when it has none
	PresetCar* GetRaceCar(); // The running Arcade Career race's preset car, or null
	int GetCarSelectMode(); // CarSelection of the car select Arcade Career opened (and its race), 0 otherwise
	void GetUnlockedPresetCars(std::vector<std::string>& Cars); // Preset names for the Arcade Presets car category
	Hash SubstituteString(Hash StringHash);
	void OnRaceEnd(bool PlayerWon); // Records a completed event (FE_ShowPostRaceScreen)
	void DeleteCompletion(const char* EntryName); // Deletes the progress file of a profile folder (<prefix><profile>) before the game deletes the profile
	void RestoreRules();
	void EndCarSelect();
	void LoadCompletion();
	void LogEventTracks();
	void SetTitle();
	extern int RaceEvent;
	extern bool RaceRulesApplied;
	extern ArcadeCareerEvent Events[ARCADECAREER_EVENTS];
	extern const int TrafficDensities[4];
	bool UsesQuickRaceCar();
	ArcadeCareerEvent& HashEvent(Hash EventHash);
	Hash GetRealEventHash(ArcadeCareerEvent& Event);
}

extern PatchGroup GVRRaceLogicPatches; // PC race logic patches, switched off for Arcade Career races with GVRRaceLogic

void SoundAI_WingmanNullCheckCodeCave();

inline injector::hook_back<int(__cdecl*)()> hb_GvrCheckpoints_SetupTrack;
int __cdecl GvrCheckpoints_SetupTrack_Hook();

inline injector::hook_back<void*(__cdecl*)(void*)> hb_FeMainMenuSub_Factory;
void* __cdecl FeMainMenuSub_Factory_Hook(void* ConstructData);
inline injector::hook_back<void(__thiscall*)(FEStateManager*)> hb_ChallengeStateManager_Start;
void __fastcall ChallengeStateManager_Start_Hook(FEChallengeStateManager* StateManager);
inline injector::hook_back<bool(__thiscall*)(FEStateManager*, int)> hb_ChallengeStateManager_HandleIsGameMode;
bool __fastcall ChallengeStateManager_HandleIsGameMode_Hook(FEChallengeStateManager* StateManager, void*, int Mode);
inline injector::hook_back<void(__thiscall*)(FEStateManager*, int, int)> hb_ChallengeStateManager_HandleOptionSelected;
void __fastcall ChallengeStateManager_HandleOptionSelected_Hook(FEChallengeStateManager* StateManager, void*, int Option, int Button);
inline injector::hook_back<void(__thiscall*)(FEStateManager*)> hb_ChallengeStateManager_HandlePadBack;
void __fastcall ChallengeStateManager_HandlePadBack_Hook(FEChallengeStateManager* StateManager);
inline injector::hook_back<void(__thiscall*)(FEStateManager*)> hb_ChallengeStateManager_HandleShowDialog;
void __fastcall ChallengeStateManager_HandleShowDialog_Hook(FEChallengeStateManager* StateManager);
inline injector::hook_back<void(__thiscall*)(FEStateManager*, unsigned int)> hb_ChallengeStateManager_HandleButtonPressed;
void __fastcall ChallengeStateManager_HandleButtonPressed_Hook(FEChallengeStateManager* StateManager, void*, unsigned int Button);
inline injector::hook_back<void(__thiscall*)(FEStateManager*, int)> hb_ChallengeStateManager_HandleChildFlowDone;
void __fastcall ChallengeStateManager_HandleChildFlowDone_Hook(FEChallengeStateManager* StateManager, void*, int ExitPoint);

inline injector::hook_back<decltype(IconScroller_AddOption)> hb_MainMenu_AddOption;
void __fastcall MainMenu_AddOption_Hook(void* Scroller, void*, void* Option);
inline injector::hook_back<decltype(MainStateManager_HandleOptionSelected)> hb_MainStateManager_HandleOptionSelected;
#define MAINSTATEMANAGER_START_CHALLENGERETURN_ADDOPTION ADDR(0x5C77C1) // FEMainStateManager::Start, back from a Challenge Series race: highlight Challenge Series (2)
void __fastcall MainStateManager_AddChallengeReturnOption_Hook(FEStateManager* StateManager, void*, FEStateOption* StateOption);
int __fastcall MainStateManager_HandleOptionSelected_Hook(void* StateManager, void*, int Option, int Button);
inline injector::hook_back<decltype(RaceStarter_StartRace)> hb_ChallengeStateManager_StartRace;
void __cdecl ChallengeStateManager_StartRace_Hook(Hash EventHash, int EntryPoint);
inline injector::hook_back<decltype(DALChallenge_GetInt)> hb_DALChallenge_GetInt;
bool __fastcall DALChallenge_GetInt_Hook(void* DAL, void*, int ValueID, int* Value, int Arg1, int Arg2, int Arg3);
inline injector::hook_back<decltype(DALChallenge_GetFloat)> hb_DALChallenge_GetFloat;
bool __fastcall DALChallenge_GetFloat_Hook(void* DAL, void*, int ValueID, float* Value, int Arg1, int Arg2, int Arg3);
inline injector::hook_back<decltype(DALChallenge_GetString)> hb_DALChallenge_GetString;
bool __fastcall DALChallenge_GetString_Hook(void* DAL, void*, int ValueID, char* Buffer, int BufferSize, int Arg1, int Arg2, int Arg3);
