#pragma once

#include "DALIDs.h"
#include "InGameFunctions.h"
#include "FEObject.h"
#include "Interfaces.h"
#include "ScreenPrintf.h"
#include "Defines.h"
#include "HudElement.h"
#include "IPlayer.h"
#include "Minimap.h"

struct GenericMessage;

struct FEngHud
{
	BYTE Bases[0x20]; // IHud, UTL::COM::Object, ICountdown
	unsigned __int64 CurrentHudFeatures;
	int mPlayerHudType;
	const char* pPackageName;
	void* pPlayer; // IPlayer*
	int PlayerNumber;
	BYTE mActionQ[0x29C]; // ActionQueue
	bool mShouldDeleteHUD;
	int mUpdateCount;
	FEObject* pSpeedSensitiveGroup;
	FEObject* pMainGroup;
	FEObject* pRvmGroup;
	FEObject* pPipMask; // FEImage*
	HudElement* pTachometer;
	HudElement* pRvm;
	HudElement* pPip;
	HudElement* pNitrous;
	HudElement* pSpeedBreakerMeter;
	HudElement* pRadarDetector;
	HudElement* pRevolutionWheel;
	HudElement* pWingmanMeter;
	HudElement* pRaceOverMessage;
	HudElement* pGenericMessage;
	HudElement* pAutoSaveIcon;
	HudElement* pRaceInformation;
	HudElement* pPursuitInformation;
	HudElement* pDriftScores;
	HudElement* pLeaderBoard;
	HudElement* pFeFadeToBlack;
	HudElement* pTimeExtension;
	HudElement* pWrongWIndi;
	Minimap* pMinimap;
	HudElement* pMenuZoneTrigger;
	HudElement* pCanyonMeter;
	bool mWasInitialized;
	bool mCurrentWidescreenSetting;
};

static_assert(offsetof(FEngHud, mPlayerHudType) == 0x28);
static_assert(offsetof(FEngHud, pPackageName) == 0x2C);
static_assert(offsetof(FEngHud, PlayerNumber) == 0x34);
static_assert(offsetof(FEngHud, pMinimap) == 0x334);
static_assert(offsetof(FEngHud, mCurrentWidescreenSetting) == 0x341);

// Pip (PS3 symbols; HudElement is 8 bytes bigger on PC and arcade)
struct Pip : HudElement
{
	void* IPipVtable[2]; // IPip
	FEObject* mPipFrame;
	bool mPipIsOnScreen;
	bool mPipCanRender;
};

static_assert(offsetof(Pip, mPipIsOnScreen) == 0x34);

// [HUD] HUDShake: PC's FEngHud::UpdateShake (0x5D53A0), cut by GVR. It sizes the HUD's main group by the player's camera shake
// (ApplyHudShake, PC 0x69AF60, also cut), or by the camera noise at 45 m/s and up, and gives the size to Minimap::Update, which GVR passes 1.0.
#define HUDSHAKE_SETWIDESCREENMODE_CALL ADDR(0x58D919) // FEngHud::Update: call FEngHud::SetWideScreenMode, right after SetHudFeatures
#define HUDSHAKE_MINIMAP_UPDATE_CALL ADDR(0x58D952)    // FEngHud::Update: call Minimap::Update(IPlayer*, 1.0, DeltaTime)
#define _CameraShakers ADDR(0xA22780)                  // tShaker[2], one for each player (PC 0xA99BE0)
#define TSHAKER_SIZE 0x20
#define _eViews ADDR(0xB10FE0)                         // eView[], by EVIEW_ID (PC 0xB4AF10)
#define HUDSHAKE_SCALE 0.2f                      // PC FEngHud::UpdateShake
#define HUDSHAKE_NOISE_SPEED 45.0f               // m/s
#define HUDSHAKE_NOISE_SCALE 0.05f
inline void(__thiscall* tShaker_GetShake)(void* Shaker, float* Shake) = (void(__thiscall*)(void*, float*))ADDR(0x641580); // GetShake(int, bVector3*) (PC 0x69AC40), the shaker in ecx
inline injector::hook_back<char(__thiscall*)(FEngHud* Hud)> hb_HUDShake_SetWideScreenMode;
char __fastcall HUDShake_SetWideScreenMode_Hook(FEngHud* Hud);
inline injector::hook_back<void(__thiscall*)(Minimap* Map, IPlayer* Player, float Scale, float DeltaTime)> hb_HUDShake_MinimapUpdate;
void __fastcall HUDShake_MinimapUpdate_Hook(Minimap* Map, void*, IPlayer* Player, float Scale, float DeltaTime);

// GenericMessage (ctor 0x58B040, vtable 0x8C3620): the HUD's flashers. The checkpoint handler (0x5894B0) flashes "NEXT CHECKPOINT" with the
// time left when you pass a checkpoint, and it stays as it is. GenericMessage_Update_Hook keeps the body counting down (CrewMeterAndSplitTimes = 2).
struct GenericMessageData // PS3 GenericMessageData
{
	char Text[96];
	Hash Icon;
	Hash Script;
	int Mode;
	int Placement;
	int State; // 0 free, 1 pending, 2 running, 3 replaced
	int Priority;
	FEObject* MessageGroup;
};
static_assert(sizeof(GenericMessageData) == 124);
#define DRIFT_FLASHER_OFFSET 48.0f // Drift events: TIME BONUS / NEXT CHECKPOINT move this far down, off the SPEED BONUS meter
inline void*(__thiscall* EFlasherGeneric_EFlasherGeneric)(void* Event, int PlayerIndex, const char* Text, Hash Icon, Hash Color, int a6, int a7, int a8) = (void*(__thiscall*)(void*, int, const char*, Hash, Hash, int, int, int))ADDR(0x62DB80);

// [HUD] PCHUDTimeBonus: GVR's checkpoint time award (GvrCheckpoint_Triggered 0x5E6460: GvrRaceTime_Limit += award, then sound 4 at call 0x5E6885, award still in EAX)
// shows nothing on the PC HUD. The stub calls EA's TimeExtension::RequestTimeExtensionMessage (0x5894B0, PC's HUD.ShowTimeExtension): a TIME BONUS +time flasher
// (0x1C075E14) and a NEXT CHECKPOINT flasher (0x6FFF3085) with DAL 1008, which is the time elapsed in these races: its call (0x5895B6) gets GVR's time left.
#define GVRCHECKPOINT_AWARD_SOUND_CALL ADDR(0x5E6885)
enum : DWORD { GVR_PLAYSOUND = ADDR(0x64ADF0) }; // cdecl (int Sound)
void GvrCheckpointAward_Stub();

// TEMPORARY: logs Lua's HUD.ShowTimeExtension calls (binding 0x61AE24, function 0x60DDB0)
#define LUA_HUD_SHOWTIMEEXTENSION_PUSH ADDR(0x61AE29)
#define HUD_SHOWTIMEEXTENSION ADDR(0x60DDB0)
void __cdecl HUD_ShowTimeExtension_Log(float Seconds);

inline unsigned __int64(__thiscall* FEngHud_DetermineHudFeatures)(FEngHud* Hud, void* Player) = (unsigned __int64(__thiscall*)(FEngHud*, void*))ADDR(0x580AE0); // 64 bit features (EAX:EDX)

inline injector::hook_back<decltype(FEngHud_DetermineHudFeatures)> hb_FEngHud_DetermineHudFeatures;
unsigned __int64 __fastcall FEngHud_DetermineHudFeatures_Hook(FEngHud* Hud, void*, void* Player);

inline const GameAddress FEngHud_SetHudFeatures_Calls[] = { 0x58D8D4, 0x58D902, 0x58EBC4, 0x58EBCD };
inline void(__thiscall* FEngHud_SetHudFeatures)(FEngHud* Hud, unsigned __int64 Features) = (void(__thiscall*)(FEngHud*, unsigned __int64))ADDR(0x580F40);
void __fastcall FEngHud_SetHudFeatures_Hook(FEngHud* Hud, void*, unsigned __int64 Features);
inline injector::hook_back<bool(*)()> hb_HUD_IsRacing; // 0x640080, GRaceStatus exists and is racing
bool HUD_NOSHint_IsRacing_Hook();
extern float AppliedMinimapWidescreenMove;
extern float AppliedGVRWidescreenMove;
void MoveMinimap(Minimap* Map, float Amount);
inline injector::hook_back<char(__thiscall*)(FEngHud* Hud)> hb_FEngHud_SetWideScreenMode;
char __fastcall FEngHud_SetWideScreenMode_Hook(FEngHud* Hud);

// 0x579DA0 (1 reference)
inline const GameAddress FEngHud_SetWideScreenMode_Calls[] =
{
	0x58D919,
};

extern const Hash CheckpointIcon;

bool HasTimeExtensionFlasher(GenericMessage* Element);

bool IsPCHudDriftEvent();

bool IsTimeExtensionFlasher(const GenericMessageData& Message);

extern const Hash TimeBonusIcon;
