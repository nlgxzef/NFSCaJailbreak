#pragma once

#include "DALIDs.h"

// GlobalVR Arcade CarbonRelease.exe addresses

// Game state
#define _SkipFE 0xA27180              // int SkipFE (Arcade default: -1, PC: 0)
#define _TheGameFlowManager 0xA2271C  // GameFlowManager TheGameFlowManager
#define _GameFlowManagerState 0xA2273C // TheGameFlowManager.CurrentGameFlowState
#define GAMEFLOW_STATE_LOADING_FRONTEND 1
#define GAMEFLOW_STATE_IN_FRONTEND 3
#define GAMEFLOW_STATE_LOADING_REGION 4
#define GAMEFLOW_STATE_LOADING_TRACK 5
#define GAMEFLOW_STATE_RACING 6

// Memory card (profiles and saves)
#define _EAXS_StreamManager 0x9FF4E8 // DWORD*
#define AUDIOPOOL_SIZE_MASK 0x4E2F0F // InitializeSoundDriver, "and eax, imm32" (25 imm32): Audio Memory Pool size with sound on = (0x1FFC000 & mask) + 0x4000, 32 MB like PC
#define _gSoundEnableFlags 0xA271E0    // int, GVR replaced PC's IsSoundEnabled/IsAudioStreamingEnabled/IsSpeechEnabled/IsNISAudioEnabled with bits (Arcade: uninitialized, GVR setup: 0x5F)
// Bits: nonzero = sound on (PC IsSoundEnabled: RW audio core, movie audio, UI sounds), 0x01 GVR's DirectSound device and its buffers, 0x02 music (PFEATrax/Pathfinder),
// 0x04 world sound effects (collisions, SoundAI), 0x08 car sound effects (with _gSoundCarFXEnableFlags), 0x10 audio streaming (PC IsAudioStreamingEnabled: NIS streams, EA Trax, moments),
// 0x20 cop/race speech (PC IsSpeechEnabled: GameSpeech), 0x40 NIS audio (PC IsNISAudioEnabled: NISSFXModule), 0x80 crew speech (PC IsMemcardEnabled in Speech::Manager::Init: UcapSpeech).
// GVR's setup (sub_659CA0) only runs with -race, which leaves EnableSound/RestoreSpeech off. Without -race: EnableSound 0x5F + RestoreSpeech 0xA0 = 0xFF.
#define _gSoundCarFXEnableFlags 0xA271E4 // int (Arcade: uninitialized, GVR setup: 0x3F, | 0x40 above 800 pixels wide)
#define _IsMemcardEnabled 0xA271EC    // int IsMemcardEnabled (Arcade: uninitialized, so 0. PC: 1)

// Unlocks
#define _UnlockAllThings 0x9D65A8     // bool UnlockAllThings (Arcade: 1, PC: 0. Set by the unlock all easter egg)
#define _FEDebugCarStateManager_vtable 0x8C8D90 // FEDebugCarStateManager vtable
#define _EnableDebugCarCustomize 0xA271E8 // bool, PS3 debug menu "Enable Debug Car Customize": FeMainMenu::AddOptions (0x59E9C0) adds CAR(DEBUG) (DEBUG_CUST_CAR, option 9) with it

// Render
#define _FEEnvMapCubeTexture 0xA78EB4 // IDirect3DCubeTexture9* (never created in Arcade build)
#define _hWnd 0xA79070                // HWND
#define _Direct3DDevice 0xA79054      // IDirect3DDevice9*
#define _eTimeOfDayLighting 0xB40D34  // eTimeOfDayLighting* (PS3: eTimeOfDayLighting::pTimeOfDayLighting)
#define _WindowedMode 0xA7906C        // int, -windowed
#define _ResetDevice 0xA790BD         // bool, eRenderFrame resets the device and sets the present parameters again
#define _g_D3DDevice 0xA79054         // IDirect3DDevice9*
#define _BackBufferWidth 0xA79060     // int
#define _BackBufferHeight 0xA79064    // int
#define _DisplayModes 0xAE732C        // {int Width, Height, RefreshRate}* begin, filled by eInitEnginePlat
#define _DisplayModesEnd 0xAE7330     // end

// Video options (PC address in parentheses)
#define _g_CarEnvironmentMapEnable 0x9D94A0 // (0xA65340)
#define _g_RoadReflectionEnable 0x9D94B8    // (0xA65358)
#define _g_MotionBlurEnable 0x9D94C0        // (0xA65360)
#define _g_ParticleSystemEnable 0x9D94CC    // (0xA6536C)
#define _g_WorldLodLevel 0x9D94D0           // (0xA65370)
#define _g_CarLodLevel 0x9D94D8             // (0xA65378)
#define _g_FSAALevel 0x9D94DC               // (0xA6537C)
#define _g_RainEnable 0x9D94E0              // (0xA65380)
#define _g_TextureFiltering 0x9D94E4        // (0xA65384)
#define _g_RacingResolution 0x9D94E8        // (0xA65388), index into the screen mode list
#define _g_VSyncOn 0x9D94F0
#define _g_VisualTreatment 0x9D94F4         // (0xA65394)
#define _g_ShadowDetail 0x9D94F8            // (0xA65398)
#define _g_ShaderDetailLevel 0x9D7FC8       // (0xA63E60)
#define _g_AudioMode 0x9D7FD8               // DAL 5055: 1 stereo, 2 surround (sub_4CD790 sets the RW mixer output 1.0/3.0 every frame from EAXSound::Update). PC: 1 by default (LoadDisplayConfig), then the saved value
#define GVRTWEAKS_SURROUNDSOUND 0x67FA14     // sub_67F510 (GvrTweaks.hoo parser, InitializeEverything after LoadDisplayConfig): SurroundSound = 1 -> mov g_AudioMode, 2 (10 bytes)
#define _g_PerformanceLevel 0xA79080        // (0xAB0AE8)
#define _g_Brightness 0xAE738C              // (0xB1EBA0)
#define _TextureMipSkip 0xA78F2C            // (0xAB09CC) Mip levels the texture loader skips in game
#define _WorldLodLow 0xB320EC               // (0xB69BBC)

// DAL
#define _gTheDALManager 0x9FECA0      // DALManager gTheDALManager
#define _FEngManager 0xA0B218 // FEngManager (cFEng* at +0)
#define _FEManager 0xA0B21C           // FEManager* FEManager::mInstance
#define MSG_WIDESCREEN_MODEHUD 0x62ED04EC
#define MSG_NORMAL_MODEHUD 0x53EC068C
#define FELISTOPTION_VALUE_COUNT 5
#define FELISTOPTION_NO_VALUE 0x881F8EFA // Unused value slot

// ArgManager (GVR command line parser)
#define _ArgManager 0xB48380          // Flags start here, 1 byte per option (option ID - 1)
#define _GVRFinishCheckpointHit 0xA1E730 // bool, GVR: set when the player hits the finish checkpoint banner (GvrCheckpoint_Triggered)
#define _GVRPlayerFinished 0xA220BC   // bool, GVR: set by Game.NotifyRaceFinished when the player finishes, never cleared (IsPlayerFinished)
#define _GVRRaceResults 0xA0C330    // GVRRaceResult[21], GVR: racers in finishing order for its results list, filled by GvrCheckpoint_Triggered
#define GVRRACERESULTS_COUNT 21

// GRaceStatus
#define _GRaceStatus 0xA1E768         // GRaceStatus* GRaceStatus::fObj
#define GRACE_TYPE_DRAG 2
#define GRACE_TYPE_KNOCKOUT_LAPS 3 // PS3 kRaceType_Knockout: the last racer of each lap is out
#define GRACE_TYPE_SPEEDTRAP 5
#define GRACE_TYPE_CANYON 13
#define GRACE_TYPE_PURSUIT_TAG 14
#define GRACE_TYPE_KNOCKOUT 15
#define GRACE_TYPE_ENCOUNTER 16
#define _IsNotEncounterRace 0xB40C39       // bool, set by DetermineRaceLength (PC: 0xB77E39)

// World / road network
#define _WRoadNetwork 0xB40CC0             // WRoadNetwork* WRoadNetwork::fgRoadNetwork
#define _GCareer 0xA1E79C                  // GCareer* GCareer::mObj (PC: 0xA982A4)
#define _GRaceDatabase 0xA1E770            // GRaceDatabase* GRaceDatabase::mObj
#define _KEY_NIKKI 0xA1E7A0                // Hash, crew member collection key
#define _ICrewMgr 0xA66164                 // ICrewMgr* Singleton<ICrewMgr>::mInstance (PC: 0xA9E870)
#define _TheOnlineManager 0xB3DB30         // OnlineManager
#define IRenderable_IHandle 0x4030C0       // PC: sub_406030
#define _GManager 0xA1E778                 // GManager* GManager::mObj
#define _RuntimeInstances 0xA1E74C         // GRuntimeInstance list head (PC: 0xA98170)

// GVR checkpoint data globals (GvrCheckpointData.hoo), GVR replaced the race parameters with these
#define _GvrNumLaps 0x9D3700               // int, GRaceParameters::GetNumLaps
#define _GvrIsLoopingRace 0xA1E732         // bool, GRaceParameters::GetIsLoopingRace
#define _GvrIsLopsidedRace 0xA1E733        // bool, GVR only: lap start and finish banners differ

// Input (GameDevice)
#define _DefaultActionBindings 0x9D45D8   // DefaultActionBinding[72], copied to every device by GameDevice::GameDevice
#define _ActionBindings 0xA1EE64          // ActionBinding[72]
#define _JoystickDevices 0xA1ED9C         // InputDevice* [8]
#define _NumJoysticks 0xA1F0F8            // int
#define _EmptyString 0x8A8DA4             // "" (PC: zerooffset)

// Loading screen
#define _LoadingScreenFadedOut 0x9D2F44      // bool, set when the loading screen finishes fading out, QuickGame waits for it before the simulation starts (PC: 0xA609AC)

// Preset cars
#define _FEMouseCursor_IsHidden 0x9D0758  // bool FEMouseCursor::IsHidden: GVR starts it at 1, so FEDrawMouseCursor never draws (PC: 0xA97B38, starts at 0)
#define _PresetCarList 0xB3FDD4           // bTList<PresetCar> (head, tail at +4) (PC: 0xB77004)
#define BCHUNK_FEPRESETCARS 0x30220
#define PRESETCAR_NUM_VINYLS 20
#define ACTION_HUDACTION_SCREENSHOT 27
#define ACTION_HUDACTION_PAUSEREQUEST 28
#define DIK_ESCAPE 0x01
#define DIK_F12 0x58

inline std::filesystem::path CurrentWorkingDirectory;
inline const char* SaveFolderName = "NFS Carbon Arcade"; // Documents\<this> (PC: NFS Carbon)
