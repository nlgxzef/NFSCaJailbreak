#include "stdafx.h"
#include "Timer.h"
#include "JailbreakStuff.h"
#include "Settings.h"
#include "CodeCaves.h"
#include "AIVehicleHuman.h"
#include "SimSystem.h"
#include "PVehicle.h"
#include "AIActionRaceBase.h"
#include "ArgManager.h"
#include "CrashLogger.h"
#include "CustomStrings.h"
#include "ArcadeCareer.h"
#include "Camera.h"
#include "CubicCameraMover.h"
#include "PCFNGs.h"
#include "MinimapIcons.h"
#include "TrackStreamer.h"
#include "DepthOfField.h"
#include "HDContentSupport.h"
#include "HDReflections.h"
#include "LightFlares.h"
#include "HookReferences.h"
#include "DALOptions.h"
#include "DALVehicle.h"
#include "DebugLog.h"
#include "ResourceFiles.h"
#include "Languages.h"
#include "CameraAI.h"
#include "CameraMover.h"
#include "FERewardCardManager.h"
#include "DrawCar.h"
#include "EAXS_StreamManager.h"
#include "EAXSound.h"
#include "eGamma.h"
#include "eViewPlatInfo.h"
#include "DriftScoring.h"
#include "FELayout.h"
#include "FEManager.h"
#include "FEngHud.h"
#include "WatchCarHUD.h"
#include "FEOption.h"
#include "FEOptionsStateManager.h"
#include "FEPlayerCarDB.h"
#include "UnlockSystem.h"
#include "FESplashScreen.h"
#include "Game.h"
#include "GameDevice.h"
#include "PCControllerSettings.h"
#include "GameSpeech.h"
#include "GRaceParameters.h"
#include "GRaceStatus.h"
#include "GRacerInfo.h"
#include "GTrigger.h"
#include "GvrCheckpointManager.h"
#include "GVRMinimapRoute.h"
#include "LoadingScreenBase.h"
#include "FEBootFlowStateManager.h"
#include "cFEngGameInterface.h"
#include "Screenshot.h"
#include "WorldMap.h"
#include "MainMenuStateManager.h"
#include "MemcardManager.h"
#include "MoviePlayer.h"
#include "PCMemcardManager.h"
#include "PhotoMode.h"
#include "PostRaceResultsScreen.h"
#include "PresetCar.h"
#include "ScreenPrintf.h"
#include "UcapSpeech.h"
#include "UserProfile.h"
#include "ArcadePresets.h"
#include "CarSelectFilters.h"
#include "CarLoader.h"
#include "VideoSettings.h"
#include "WidescreenHUD.h"
#include "RvmPip.h"
#include "GCareer.h"
#include "cFEng.h"
#include "SFXObj_PFEATrax.h"
#include "AIPerpVehicle.h"
#include "CAnimChooser.h"
#include "FEAnyMovieScreen.h"
#include "GenericMessage.h"
#include "INIS.h"
#include "LeaderBoard.h"
#include "LuaBindery.h"
#include "MovieAudioClock.h"
#include "NISActivity.h"
#include "PCBootFlowStateManager.h"
#include "RaceInformation.h"
#include "SpeedBreakerMeter.h"
#include "SplitTime.h"
#include "Tachometer.h"
#include "FEngFont.h"
#include "TimeExtension.h"
#include "cFEngRender.h"
#include "CAnimScene.h"
#include "ChallengeSlot.h"
#include "DALEvent.h"
#include "DALFeVehicle.h"
#include "FeCarSelect.h"
#include "FECarSelectStateManager.h"
#include "FEMemcardStateManager.h"
#include "FeChallengeSeries.h"
#include "GameFlowManager.h"
#include "LocalPlayer.h"
#include "eEffect.h"
#include "ExeVersion.h"

int Init()
{
	CurrentWorkingDirectory = std::filesystem::current_path();

	ReadSettings();
	if (Enabled == ENABLED_OFF) return 0;

	InstallTimeOfDay(); // [Display] TimeOfDayLighting, RandomTimeOfDay

	char ExePath[MAX_PATH];
	GetModuleFileNameA(NULL, ExePath, MAX_PATH);
	GameDirectory = std::filesystem::path(ExePath).parent_path();

	if (CrashHandler)
	{
		AddVectoredExceptionHandler(0, CrashLogger_Handler);
		injector::MakeCALL(ADDR(0x558BFE), cFEngRender_RenderObject_RenderPolyBatch_Stub, true); // Logs the FE object of crashes in FE drawing
	}

	// Arcade Career switches some race patches per race, keep their original bytes before they get patched
	if (ArcadeCareerEnabled) ArcadeCareer::Init();

	// --- Boot ---

	// Skip dongle check (InitializeEverything)
#ifndef CARBONRELEASE_JUNE
	if (SkipDongleCheck) injector::MakeJMP(ADDR(0x652BF2), ADDR(0x652C90), true);
#else
	if (SkipDongleCheck)
	{
		injector::WriteMemory<BYTE>(JUNE_INITIALIZEEVERYTHING_DONGLEERROR_VALUE, 0, true);
		injector::MakeJMP(JUNE_INITIALIZEEVERYTHING_DONGLECHECK, JUNE_INITIALIZEEVERYTHING_DONGLECHECK_END, true);
	}
#endif

	if (BootToFrontEnd)
	{
		// Don't run GVR command line setup (same as -forceFE): it forces SkipFE and quits if -race is missing (InitializeEverything)
		injector::WriteMemory<BYTE>(ADDR(0x652A49), 0xEB, true);

		// Boot into the front end instead of the GVR race starter (main)
		injector::WriteMemory<int>(_SkipFE, 0, true);

		// Don't read GVR checkpoint data without a race name (GvrCheckpointManager::Init)
		hb_GvrCheckpointManager_LoadCheckpointData.fun = injector::MakeJMP(ADDR(0x5D61C3), GvrCheckpointManager_LoadCheckpointData_Hook, true).get(); // GvrCheckpointManager::Init
		injector::MakeCALL(ADDR(0x5E1E65), GvrCheckpointManager_LoadCheckpointData_Hook, true); // GVR checkpoint setup on track load

		// Racers that start past GVR's start banner (the game's grids): count their start line
		if (GVRStartLineFix) injector::MakeCALL(GVRCHECKPOINT_TRIGGERED_CALL, GvrCheckpoint_Triggered_Hook, true);

		// Fix crash when FE environment map faces are loaded (cube texture is NULL)
		injector::MakeJMP(ADDR(0x6C5B9A), FEEnvMapFaceLoadedCodeCave, true);

		// Don't render the GVR loading screen instead of the front end (eRenderFrame: GameFlowState < IN_FRONTEND)
		injector::WriteMemory<BYTE>(ADDR(0x6DD83D), 3, true);
	}

	// --- Audio ---

	// Enable sound: GVR's command line setup is the only thing that sets the sound flags, they stay 0 (no audio at all) without it
	// Same values as the GVR setup, car effects as above 800 pixels wide
	if (EnableSound)
	{
		injector::WriteMemory<int>(_gSoundEnableFlags, 0x5F, true);
		injector::WriteMemory<int>(_gSoundCarFXEnableFlags, 0x7F, true);
	}

	// Audio mode from the options and the saved settings like PC: GvrTweaks.hoo's "SurroundSound = 1" set surround on every boot, after the saved setting loaded
	if (PCAudioMode) injector::MakeNOP(GVRTWEAKS_SURROUNDSOUND, 10, true);

	// Audio mode in the pause menu's audio options too, EAXSound::Update applies it every frame
	if (PauseMenuAudioMode) injector::MakeNOP(FEOPTIONS_AUDIOMODE_INGAME_JZ, 2, true);

	// Audio Memory Pool: 32 MB on PC and the arcade, full once free roam loaded (engine synths, NIS sample data, paths overflowed to the main heap)
	if (AudioPoolSize > 32 && AudioPoolSize <= 256)
		injector::WriteMemory<int>(AUDIOPOOL_SIZE_MASK + 1, AudioPoolSize * 0x100000 - 0x4000, true); // and eax, imm32

	// AI skill: GVR's AIPerpVehicle::ComputeSkill (0x406410) ends with "skill > 0: skill = 1", so every racer drives at full skill whatever the difficulty and catch-up.
	// PC keeps the computed skill (quick race skill table by difficulty, catch-up, canyon and tutorial adjustments).
	if (PCAISkill) injector::WriteMemory<BYTE>(AIPERPVEHICLE_COMPUTESKILL_MAXSKILL_JNZ, 0xEB, true); // jnz -> jmp: skip the full skill

	// Music: PC's music for each race type (crew and canyon score, pursuit music) instead of GVR's licensed songs for every race
	if (PCRaceMusic || EATraxOffFix) HookReferences(hb_SFXObj_PFEATrax_RefreshAndSetPFSTATE, SFXOBJ_PFEATRAX_REFRESHANDSETPFSTATE, SFXObj_PFEATrax_RefreshAndSetPFSTATE_Hook, SFXObj_PFEATrax_RefreshAndSetPFSTATE_Calls);

	// --- Resources ---
	// Extra resource files with PC content, loaded with GlobalB and InGameB, win over the game's (AnimDirectory, PresetCars)
	if (ExtraResources) ExtraResources_Install();
	if (ExtraLanguageFile) JailbreakLanguageFile_Install();
	if (ExtraLanguageFile || FallbackToEnglishSubs) StringTable_Install();
	if (LoadAnyLanguage || LanguageFormats) Languages_Install();
	if (LanguageSelect) LanguageSelect_Install();
	FEngFont_InstallReplacements(); // [FontReplacements]: fonts language mods made for PC don't have
	if (LanguageSelect || InterfaceOptionLanguage) SavedLanguage_Install();
	if (PCRaceMusic == PCRACEMUSIC_OPTION) // The Composed Music option in the audio options
	{
		DALOptions_InstallIntHooks();
		hb_AudioOptions_AddDalOption.fun = injector::MakeCALL(AUDIOOPTIONS_ADDEATRAX, AudioOptions_AddDalOption_Hook, true).get();
	}
	if (InterfaceOptionLanguage)
	{
		DALOptions_InstallIntHooks();
		hb_InterfaceOptions_AddDalOption.fun = injector::MakeCALL(INTERFACEOPTIONS_ADDFIRSTOPTION, InterfaceOptions_AddDalOption_Hook, true).get();
	}

	// Speech: restore PC's speech streams, GVR removed them (EAXS_StreamManager_Setup, GameSpeech_Init, UcapSpeech_Init)
	if (RestoreSpeech)
	{
		injector::WriteMemory<int>(_gSoundEnableFlags, *(int*)_gSoundEnableFlags | 0xA0, true); // copspeech (0x20) and ucap speech (0x80)
		injector::WriteMemory<BYTE>(ADDR(0x4E61E3), 0x28, true); // Stream manager size: 4 stream slots (Main)
		injector::WriteMemory<BYTE>(ADDR(0x4E64CE), 0x28, true); // Stream manager size: 4 stream slots (In-game)
		injector::WriteMemory<BYTE>(ADDR(0x4CE926), 4, true); // EAXS_StreamManager_GetStream: Allow indices 2 and 3
		hb_EAXS_StreamManager_Setup.fun = injector::MakeCALL(ADDR(0x4E6219), EAXS_StreamManager_Setup_Hook, true).get();
		injector::MakeCALL(ADDR(0x4E652E), EAXS_StreamManager_Setup_Hook, true);
		injector::MakeCALL(ADDR(0x4E653D), EAXS_StreamManager_Setup_Hook, true);
		hb_GameSpeech_Init.fun = injector::ReadMemory<decltype(hb_GameSpeech_Init.fun)>(ADDR(0x94E5A4), true);
		injector::WriteMemory(ADDR(0x94E5A4), GameSpeech_Init_Hook, true);
		hb_UcapSpeech_Init.fun = injector::ReadMemory<decltype(hb_UcapSpeech_Init.fun)>(ADDR(0x94E054), true);
		injector::WriteMemory(ADDR(0x94E054), UcapSpeech_Init_Hook, true);
	}

	// Speech cache shutdown: close its memory pool before freeing the pool's memory (crash on exit with speech samples cached)
	if (SpeechCacheShutdownFix)
	{
		injector::MakeCALL(SPEECHCACHE_SHUTDOWN_FREE_CALL, SpeechCache_Shutdown_DeferFree, true);
		injector::MakeCALL(SPEECHCACHE_SHUTDOWN_CLOSEPOOL_CALL, SpeechCache_Shutdown_DeferClosePool, true);
		for (DWORD Call : SpeechCache_Shutdown_Calls) injector::MakeCALL(Call, SpeechCache_Shutdown_Hook, true);
	}

	// --- Front End ---

	// Splash screen: NFSCa Jailbreak version under the game version, credits after the copyright (FESplashScreen::FESplashScreen)
	if (!DisableTakeover) injector::MakeCALL(ADDR(0x5B8337), FESplashScreen_PrintVersion_Hook, true);

	// Splash screen: bring the logo in when its texture is loaded and show the American version's ESRB notice, like PC; PS3's start prompt
	if (PCSplashScreen)
	{
		hb_FESplashScreen_TextureLoaded.fun = injector::ReadMemory<decltype(hb_FESplashScreen_TextureLoaded.fun)>(FESPLASHSCREEN_TEXTURELOADED_CALLBACK, true);
		injector::WriteMemory(FESPLASHSCREEN_TEXTURELOADED_CALLBACK, FESplashScreen_TextureLoaded, true);
	}
	if (PCSplashScreen || SplashScreenStartPrompt)
		hb_FESplashScreen_SetStartPrompt.fun = injector::MakeCALL(FESPLASHSCREEN_SET_START_PROMPT, FESplashScreen_SetStartPrompt_Hook, true).get();

	// Splash screen: EA HD blurb on HD screens, like PS3
	if (SplashScreenHDBlurb) injector::MakeCALL(FESPLASHSCREEN_HIDE_HD_GROUP, FESplashScreen_SetHDGroupVisibility_Hook, true);

	// Window title: "Need for Speed(TM) Carbon Arcade" instead of "Need for Speed(TM) Carbon" (InitializeEverything)
	if (!DisableTakeover) injector::WriteMemory<const char*>(ADDR(0x652A55) + 1, WINDOW_TITLE, true);

	// Fix alt+tab: release the GVR loading bar vertex buffer before resetting the D3D device, Reset fails forever otherwise (D3D device reset)
	if (AltTabFix) hb_D3DReset_ReleaseResources.fun = injector::MakeCALL(ADDR(0x6D9633), D3DReset_ReleaseResources_Hook, true).get();

	// Fix crash when a movie ends: free the movie's video buffers through the allocator that allocated them like PC (MoviePlayer renderable operations vtable)
	if (MovieCrashFix)
	{
		injector::WriteMemory(ADDR(0x8B82F0), MovieRenderableOperations_ReleaseBuffers, true);
		// No audio clock without the sound system (MovieAudioClock::GetTime locks it unchecked)
		hb_MovieAudioClock_GetTime = injector::ReadMemory<decltype(hb_MovieAudioClock_GetTime)>(MOVIEAUDIOCLOCK_GETTIME_SLOT, true);
		injector::WriteMemory(MOVIEAUDIOCLOCK_GETTIME_SLOT, MovieAudioClock_GetTime_Hook, true);
	}

	// Movies: Accept, Back and Start skip every movie, a movie whose picture stops ends
	if (SkippableMovies || MovieStallFix)
	{
		hb_FEAnyMovieScreen_NotificationMessage = injector::ReadMemory<decltype(hb_FEAnyMovieScreen_NotificationMessage)>(FEANYMOVIESCREEN_NOTIFICATIONMESSAGE_SLOT, true);
		injector::WriteMemory(FEANYMOVIESCREEN_NOTIFICATIONMESSAGE_SLOT, FEAnyMovieScreen_NotificationMessage_Hook, true);
	}

	// Fix crash in audio options (EAXSound+0x74 is NULL with GVR audio driver)
	if (AudioOptionsCrashFix) HookReferences(hb_EAXSound_IsAudioModeAvailable, ADDR(0x4D2E10), EAXSound_IsAudioModeAvailableCodeCave, EAXSound_IsAudioModeAvailable_Calls);

	// --- Race ---

	// Force GVR options after the command line is parsed (-noautoreset: player car can never start moving otherwise, -eaforcefeedback, -beacons)
	if (NoAutoReset || WheelForceFeedback || RoofBeacon != ROOFBEACON_GVR) hb_ArgManager_Parse.fun = injector::MakeCALL(ADDR(0x6528AD), ArgManager_Parse_Hook, true).get();

	// The race patches below are recorded in GVRRaceLogicPatches, so Arcade Career races can switch them back to GVR's race logic (ArcadeCareer::ApplyRaceRules)
	if (PCRaceLogic)
	{
		// Racers never cross the GVR starting line banner (Game_StartRaceTimers)
		GVRRaceLogicPatches.Record(ADDR(0x60E62E), 5, [] { hb_GRacerInfo_StartRace.fun = injector::MakeCALL(ADDR(0x60E62E), GRacerInfo_StartRace_Hook, true).get(); });

		// Run EA's race script trigger handler (checkpoints, finish line, laps) instead of sending every trigger to GVR's checkpoint system (luaU_undump)
		GVRRaceLogicPatches.Record(ADDR(0x612405), 5, [] { hb_Lua_LoadFunction.fun = injector::MakeCALL(ADDR(0x612405), Lua_LoadFunction_Hook, true).get(); }); // LoadConstants
		GVRRaceLogicPatches.Record(ADDR(0x61362A), 5, [] { injector::MakeCALL(ADDR(0x61362A), Lua_LoadFunction_Hook, true); }); // luaU_undump

		// Let race finish line triggers be enabled like PC. GVR keeps triggers with flag 0x2000 (finish lines) disabled and ends races with its own banners.
		GVRRaceLogicPatches.Record(ADDR(0x5D68AC), 1, [] { injector::WriteMemory<BYTE>(ADDR(0x5D68AC), 0xEB, true); }); // GTrigger::Enable
		GVRRaceLogicPatches.Record(ADDR(0x5DDCBC), 1, [] { injector::WriteMemory<BYTE>(ADDR(0x5DDCBC), 0xEB, true); }); // GTrigger::AddActivationRef

		// Send trigger enter messages like PC (race script trigger handlers) instead of handling race checkpoints with GVR's checkpoint system (GTrigger::HandleEvent)
		GVRRaceLogicPatches.Record(ADDR(0x5FFE60), 5, [] { injector::MakeJMP(ADDR(0x5FFE60), GTrigger_SendEnterMessageCodeCave, true); });
		GVRRaceLogicPatches.Record(ADDR(0x5FFCB5), 18, [] { injector::MakeNOP(ADDR(0x5FFCB5), 18, true); }); // Handle trigger events outside races too, like PC
		GVRRaceLogicPatches.Record(ADDR(0x5FFDDB), 5, [] { injector::MakeJMP(ADDR(0x5FFDDB), ADDR(0x5FFE0A), true); }); // Don't look up the GRacerInfo of the simable (GRaceStatus may not exist, PC doesn't)

		// Game.NotifyCheckpointReached: take the checkpoint index like PC, not the trigger (LuaBindery::BindCustomMethods)
		GVRRaceLogicPatches.Record(ADDR(0x61AFD7), 4, [] { injector::WriteMemory(ADDR(0x61AFD7), Game_NotifyCheckpointReached, true); });
		GVRRaceLogicPatches.Record(ADDR(0x61AFE0), 5, [] { injector::MakeCALL(ADDR(0x61AFE0), ADDR(0x616650), true); }); // Bind with (ISimable*, int) arguments like Game.NotifyLapFinished

		// Disable the GVR race timer (InitialTime + checkpoint TimeAward from GvrCheckpointData.hoo), it ends races on its own on top of the race's own time limit (GRaceStatus update)
		GVRRaceLogicPatches.Record(ADDR(0x5FEA47), 5, [] { injector::MakeNOP(ADDR(0x5FEA47), 5, true); });

		// Don't show GVR's "You did not finish" sign after a finished race, GVR only counts its own finish checkpoint banner (PostRaceResultsScreen)
		GVRRaceLogicPatches.Record(ADDR(0x586778), 5, [] { injector::MakeCALL(ADDR(0x586778), GVRPostRaceResults_PlayerFinished_Hook, true); });
	}

	// Set up car lots, shops, safehouses, speedtraps, finish lines, encounter targets and other world triggers like PC (GTrigger::GTrigger)
	if (PCTriggers) GVRRaceLogicPatches.Record(ADDR(0x5ED6CB), 5, [] { injector::MakeJMP(ADDR(0x5ED6CB), GTrigger_SetupTemplateCodeCave, true); });

	// Show every tollbooth's icon in the loaded part of the map. Commented out: the icons show up without it
//	if (TollboothIconFix)
//	{
//		injector::MakeCALL(GTRIGGER_REFRESHPARTICLEEFFECTS_CALL_SPAWNICONS, GTrigger_RefreshParticleEffects_SpawnIcons_Hook, true);
//		injector::MakeCALL(GTRIGGER_NOTIFYCOLLISIONPACKLOADED_CALL_1, GTrigger_NotifyCollisionPackLoaded_Hook, true);
//		injector::MakeCALL(GTRIGGER_NOTIFYCOLLISIONPACKLOADED_CALL_2, GTrigger_NotifyCollisionPackLoaded_Hook, true);
//	}

	// Event, car lot and safehouse triggers and their map icons on, like PC
	if (TriggerAvailability)
	{
		injector::MakeJMP(GCAREER_UPDATETRACKAVAILABILITY_JMP_1, GCareer_UpdateTrackAvailability_Hook, true);
		injector::MakeCALL(GCAREER_UPDATETRACKAVAILABILITY_CALL_2, GCareer_UpdateTrackAvailability_Hook, true);
		injector::MakeCALL(GCAREER_UPDATETRACKAVAILABILITY_CALL_3, GCareer_UpdateTrackAvailability_Hook, true);
		injector::MakeCALL(GMANAGER_REFRESHBINTRIGGERS_CALL_POSTSTART, GManager_RefreshBinTriggers_Hook, true);
		injector::MakeCALL(GMANAGER_REFRESHBINTRIGGERS_CALL_SETBIN, GManager_RefreshBinTriggers_Hook, true);
	}

	// Pursuit breaker icons on the minimap and world map, like PC
	if (PursuitBreakerIcons)
	{
		for (DWORD Callback : _GManager_AddIconForTrackMarker_Callbacks) injector::WriteMemory<void*>(Callback, GManager_AddIconForTrackMarker, true);
		injector::MakeCALL(GMANAGER_HIDEPURSUITBREAKERICON_CALL, GManager_HidePursuitBreakerIcon, true);
	}

	// Let the chase cameras follow the car's movement with lag like PC. Outside career races (GVR_UseScriptIntroNIS) GVR points them along the car and snaps them behind it (CubicCameraMover, 0x45DB80)
	// The caroverride ini's cameralock also scales how long the camera takes to turn with the car (vForwardDuration, CubicCameraMover::Update)
	if (PCChaseCamera != PCCAMERA_OFF)
	{
		injector::MakeCALL(CHASECAMERA_USESCRIPTINTRONIS_CALL_1, ChaseCamera_UseScriptIntroNIS_Hook, true);
		injector::MakeCALL(CHASECAMERA_USESCRIPTINTRONIS_CALL_2, ChaseCamera_UseScriptIntroNIS_Hook, true);
	}

	// Let the player choose the hood camera like PC, GVR makes it unselectable (IsPlayerCameraSelectable)
	if (HoodCamera != PCCAMERA_OFF) injector::MakeJMP(HOODCAMERA_SELECTABLE_CHECK, HoodCamera_SelectableCodeCave, true);

	if (PCRaceProgress)
	{
		// Use EA's race route metrics instead of GVR's (lap count and looping flag from the race parameters, circuit segments, lap offsets)
		injector::MakeCALL(ADDR(0x608DFB), GRaceStatus_DetermineRaceLength_Hook, true); // Game_StartRace
		injector::MakeCALL(ADDR(0x5FBEFA), GRaceParameters_GenerateIndex_NumLapsCodeCave, true); // GRaceParameters::GenerateIndex: number of laps from the race parameters like PC, not the GVR checkpoint data
		injector::MakeCALL(ADDR(0x5FC062), GRaceParameters_GenerateIndex_IsLoopingRaceCodeCave, true); injector::MakeNOP(ADDR(0x5FC067), 1, true); // and the looping race flag
		HookReferences(hb_GRaceStatus_DetermineRaceLength, ADDR(0x5F8EF0), GRaceStatus_DetermineRaceLength, GRaceStatus_DetermineRaceLength_Calls);
		injector::MakeCALL(ADDR(0x5F2C1A), RouteNode_SetRaceDistanceCodeCave, true); // GRaceStatus::DetermineSegmentLength
		injector::MakeJMP(ADDR(0x5F2748), GRaceStatus_DetermineSegmentLength_RouteCountCodeCave, true); // and its road segment copy (overflowed with EA's segments)
		HookReferences(hb_GRaceStatus_GetSegmentLength, ADDR(0x5F9B10), GRaceStatus_GetSegmentLength, GRaceStatus_GetSegmentLength_Calls);
		HookReferences(hb_GRaceStatus_GetLapLength, ADDR(0x5F9B90), GRaceStatus_GetLapLength, GRaceStatus_GetLapLength_Calls);

		// Compute the race completion percentage like PC: from the route distance, not from GVR banners and the last triggered checkpoint (GRacerInfo::Update)
		injector::MakeCALL(ADDR(0x5FAEA0), GRaceStatus_GetRouteLapLength, true);
		injector::MakeCALL(ADDR(0x5FB06E), GRacerInfo_GetDistToNextCheckpoint_Hook, true);
		injector::MakeCALL(ADDR(0x5FB096), GRaceStatus_UpdatePctRaceComplete_Hook, true);
	}

	// Spawn the player's crew wingman in crew races and the crew tutorial (GVR removed it from Game_InitRacers)
	if (SpawnWingmen) injector::MakeCALL(ADDR(0x619EB0), Game_InitRacers_SpawnWingmen, true);

	// Restore Lua Game.SetRacerGoal (GVR bound it to a nullsub), racers need it to count as racing (crew blocker targets)
	if (RacerGoals) injector::WriteMemory(ADDR(0x61AF5C), Game_SetRacerGoal, true);

	// Restore Lua bindings GVR replaced with an empty function (LuaBindery::BindCustomMethods)
	if (FinishCamera) injector::WriteMemory(ADDR(0x61B07A), Game_PlayFinishCamera, true); // Game.PlayFinishCamera
	if (FinishCamera) injector::MakeJMP(CANIMCHOOSER_COMPAREFINISHCAMNIS_WON, CompareFinishCamNIS_WonCodeCave, true); // Pick winning cameras when the player's crew won (CAnimChooser::CompareFinishCamNIS)
	if (FinalizeRaceStats)
	{
		injector::MakeCALL(GRACESTATUS_FINALIZERACESTATS_CALL_CALCULATERANKING, GRaceStatus_FinalizeRaceStats, true);
		injector::MakeCALL(GRACESTATUS_FINALIZERACESTATS_CALL_CALCULATERANKING_CANYON, GRaceStatus_FinalizeRaceStats, true);
		injector::MakeCALL(GRACESTATUS_FINALIZERACESTATS_CALL_ENTERPOSTRACEFLOW, GRaceStatus_FinalizeRaceStats, true);
		injector::WriteMemory<void*>(LUA_GRACESTATUS_FINALIZERACESTATS_MOV + 1, GRaceStatus_FinalizeRaceStats, true);
	}
	if (AdaptiveDifficulty)
	{
		injector::MakeCALL(UPDATEADAPTIVEDIFFICULTY_CALL_KNOCKOUTRACER, GRaceStatus_UpdateAdaptiveDifficulty, true);
		injector::MakeCALL(UPDATEADAPTIVEDIFFICULTY_CALL_NOTIFYRACEFINISHED, GRaceStatus_UpdateAdaptiveDifficulty, true);
		injector::MakeCALL(UPDATEADAPTIVEDIFFICULTY_CALL_RESTARTRACE, GRaceStatus_UpdateAdaptiveDifficulty, true);
		injector::MakeCALL(UPDATEADAPTIVEDIFFICULTY_CALL_ENGINEBLOWN, GRaceStatus_UpdateAdaptiveDifficulty, true);
		injector::MakeCALL(UPDATEADAPTIVEDIFFICULTY_CALL_VEHICLEDESTROYED, GRaceStatus_UpdateAdaptiveDifficulty, true);
		injector::MakeCALL(SYNCRONIZEADAPTIVEBONUS_CALL_INITRACERS, GRaceStatus_SyncronizeAdaptiveBonus, true);
		injector::MakeCALL(GETADAPTIVEBONUS_CALL_COMPUTESKILL, GRaceStatus_GetAdaptiveBonus, true);
	}
	if (StopMasterTimer)
	{
		injector::MakeCALL(GRACESTATUS_STOPMASTERTIMER_CALL_ABANDONRACE, GRaceStatus_StopMasterTimer, true);
		injector::WriteMemory<void*>(LUA_GRACESTATUS_STOPMASTERTIMER_MOV + 1, GRaceStatus_StopMasterTimer, true);
	}
	if (NotifyRaceFinishedCrashFix) injector::WriteMemory(LUABINDERY_NOTIFYRACEFINISHED_PUSH, Game_NotifyRaceFinished_Lua, true); // Game.NotifyRaceFinished(nil)
	if (CrewVehicleLoadedFix) injector::WriteMemory(LUABINDERY_ISCREWVEHICLELOADED_PUSH, Game_IsCrewVehicleLoaded, true); // Game.IsCrewVehicleLoaded

	// Don't replace the race intro NIS with a GVR one picked by car count (INTRO12, INTRO01NG02...), use the one the race asks for like PC (CAnimChooser::ChooseAnim)
	if (PCIntroNIS) injector::MakeNOP(ADDR(0x44A8E5), 13, true);

	if (ReturnToFrontEnd)
	{
#ifndef CARBONRELEASE_JUNE // The June exe does these like PC
		// EAXSound::UnloadInGame: only reset the sound state managers like PC, GVR deletes them too.
		// They're only created on boot (the arcade never goes back in game after unloading), so the next in-game load crashed (StartNewGamePlay, NULL player car state manager).
		injector::MakeJMP(ADDR(0x4E568B), ADDR(0x4E569D), true);

		// Fix crash loading the frontend after a race: GVR's IDynamicMixer::DestroyInstance (track unload) also frees the mix master (dword_A01BB0), only the boot init creates it again
		// PC (sub_54D450) only destroys the mix map, keep the master
		injector::MakeNOP(ADDR(0x507A50), 10, true); // dword_A01BB0 = 0
		injector::MakeJMP(ADDR(0x507A6C), ADDR(0x507A7A), true); // Free
#endif

		// Keep the visual treatment (vignette) object after a race like PC, GVR frees it on track unload because the cabinet quits after a race. The front end renderer crashes without it (TrackLoader::Unload)
		injector::MakeNOP(ADDR(0x650FDE), 5, true);

		// Go back to the front end after quitting a race like PC, GVR only unloads the track and region and stays on a black screen (FEManager quit to FE)
		hb_UnloadTrackAndRegion.fun = injector::MakeCALL(ADDR(0x549F4C), UnloadTrackAndRegion_Hook, true).get();

		// Keep the track streaming memory pool after a race like PC, GVR deletes it on region unload and it's only created at boot. The front end loads into it (RegionLoader::Unload)
		injector::MakeNOP(ADDR(0x653351), 5, true);

#ifndef CARBONRELEASE_JUNE
		// Keep the sound interfaces (.csi files: engines, skids, sirens, turbo...) registered after a race like PC, GVR frees them (EAXSound::UnloadInGame -> sub_4E3C40).
		// Only the boot load (0x4E68F0) reads them, so every sound that uses them was gone after the first return to the front end
		injector::MakeNOP(ADDR(0x4E5727), 5, true);
#endif

		// Keep DYNTEX.BIN open after a race like PC (0x6B7CB8) and only unload its textures. GVR closes it and only the boot opens it,
		// so loading tips had no picture after the first return to the front end (RegionLoader::Unload)
		injector::MakeCALL(ADDR(0x653278), ADDR(0x514F70), true); // eUnloadStreamingTexturePack -> eUnloadAllStreamingTextures

#ifndef CARBONRELEASE_JUNE
		// Keep the front end's language file on region unload like PC: LoadLanguageResources(true, false, false, false), GVR passes false (RegionLoader::Unload)
		injector::WriteMemory<DWORD>(ADDR(0x653355), 0x6A535353, true); // push ebx x3, push 1
		injector::WriteMemory<BYTE>(ADDR(0x653359), 1, true);
#endif
	}

	// Clear GVR's player finished flag when a race or free roam starts, it holds the brakes after a race (GRaceStatus::SetRacing)
	// Remove the GVR loading bar when going to free roam, GVR only removes it when an NIS starts (GRaceStatus::SetRoaming)
	if (ReleaseBrakesAfterRace || DebugLogEnabled) hb_GRaceStatus_SetRacing.fun = injector::MakeCALL(ADDR(0x608CA4), GRaceStatus_SetRacing_Hook, true).get();
	if (ReleaseBrakesAfterRace || FreeRoamLoadingFix || DebugLogEnabled) hb_SetRoaming_ELoadingScreenOff.fun = injector::MakeCALL(ADDR(0x5F8934), SetRoaming_ELoadingScreenOff_Hook, true).get();

	if (DebugLogEnabled && AudioTrace) AudioTrace_Install(); // TEMPORARY: audio files opened, files missing
	if (DebugLogEnabled)
	{
		hb_PVehicle_SetDriverStyle.fun = injector::ReadMemory<decltype(hb_PVehicle_SetDriverStyle.fun)>(ADDR(0x8E3B28), true);
		injector::WriteMemory(ADDR(0x8E3B28), PVehicle_SetDriverStyle_Log, true); // TEMPORARY: drift driver style log
		hb_INIS_Construct.fun = injector::MakeCALL(ADDR(0x70D61E), INIS_Construct_Log, true).get(); // TEMPORARY: NIS creation log
		HookReferences(hb_cFEng_QueuePackageMessage, ADDR(0x5938E0), cFEng_QueuePackageMessage_LogHook, cFEng_QueuePackageMessage_Calls); // TEMPORARY: package message log
		HookReferences(hb_GamePrintf_459B60, ADDR(0x459B60), GamePrintf_Log, GamePrintf_459B60_Calls); // TEMPORARY: game printf log
		HookReferences(hb_GamePrintf_7954E0, ADDR(0x7954E0), GamePrintf_Log, GamePrintf_7954E0_Calls); // TEMPORARY: game printf log
	}

	// Pause the input during loading and scenes like PC (SimSystem::UpdateState)
	if (PCInputPausing) SimSystem_InputPausing_Install();

	// Shift to reverse when braking at a stop like PC (AIVehicleHuman::DoAutoReverse)
	if (AutoReverse) HookReferences(hb_AIVehicleHuman_DoAutoReverse, ADDR(0x410E40), AIVehicleHuman_DoAutoReverse, AIVehicleHuman_DoAutoReverse_Calls);

	// Enable the speedbreaker like PC (DALVehicle::GetInt, 2033)
	if (SpeedBreaker) injector::MakeJMP(ADDR(0x4A2AB6), DALVehicle_GetInt_SpeedBreakerCodeCave, true);

	// Stop the car after a reset like PC, GVR gives it 22.35 m/s (~80 km/h) to keep the cabinet moving (ResetCar, sub_6ADC10)
	if (StopCarOnReset) injector::MakeNOP(ADDR(0x6ADC60), 16, true);

	// Show the PC post race results instead of the GVR results card, record Arcade Career completion
	if (PCPostRaceResults || ArcadeCareerEnabled) HookReferences(hb_FE_ShowPostRaceScreen, ADDR(0x60F0C0), FE_ShowPostRaceScreen_Hook, FE_ShowPostRaceScreen_Calls);

	if (PCPostRaceResults)
	{

		// Always push the post race state manager on results requests, GVR only does it once for online races (FEManager::OnPauseRequest)
		injector::MakeNOP(ADDR(0x558075), 6, true);
		injector::MakeNOP(ADDR(0x558082), 6, true);

		// Show PC's results screen (FePostRaceResults.fng) instead of GVR's card when the PC package is in the game files
		HookReferences(hb_GetPostRaceResultsPackageName, ADDR(0x640690), GetPostRaceResultsPackageName_Hook, GetPostRaceResultsPackageName_Calls);
		HookReferences(hb_FePostRaceResults_Setup, ADDR(0x586160), FePostRaceResults_Setup_Hook, FePostRaceResults_Setup_Calls);
		hb_FePostRaceResults_NotificationMessage.fun = injector::ReadMemory<decltype(hb_FePostRaceResults_NotificationMessage.fun)>(FEPOSTRACERESULTS_VTABLE_NOTIFICATIONMESSAGE, true);
		injector::WriteMemory(FEPOSTRACERESULTS_VTABLE_NOTIFICATIONMESSAGE, FePostRaceResults_NotificationMessage_Hook, true);

		// Don't quit the game 7.5 seconds after the post race results screen shows up (PostRaceResultsScreen::NotificationMessage)
		injector::MakeNOP(ADDR(0x5899B9), 10, true);
		injector::MakeNOP(ADDR(0x5899D7), 10, true);
	}

	// Don't load GvrTuning\AIListCareer.ini and GvrTuning\presetcars.ini, so race opponents get the race's opponent car like PC instead of a random upgraded GVR AI preset car (GRacerInfo::CreateVehicle)
	if (DisableAIPresetIni) injector::MakeJMP(ADDR(0x5E2BD8), ADDR(0x5E2C6A), true);

	// Don't load GvrTuning\AIAction*.ini (Boss, BossFT, BunnyRabbit, Multiplayer, StayNear), AI actions keep GVR's built-in values (AI action tuning constructor)
	if (DisableAIActionIni) injector::MakeNOP(ADDR(0x4350CF), 8, true); // push edx; mov ecx, esi; call LoadTuningIni

	// Don't load GvrTuning\steering.ini (force feedback, steering dampener and collision force values)
	if (DisableSteeringIni) injector::MakeNOP(ADDR(0x63CC36), 5, true);

	// Don't load GvrTuning\caroverride*.ini or apply the car overrides, use the car's own handling like PC. GVR swaps every car's attributes for the DB9's (car_override) and raises the grip, which also kills drifting (PVehicle::Construct)
	if (DisableCarOverrideIni == CAROVERRIDE_DISABLED)
	{
		injector::MakeJMP(ADDR(0x6965FC), ADDR(0x69663E), true); // GvrLoadCarOverrides
		injector::MakeJMP(ADDR(0x696D85), ADDR(0x696DEB), true); // Apply overrides to attributes
		GvrCarOverrides_Reset(); // The loader sets these defaults
	}

	// Don't load the CustomCars lookup inis (PVehicle::Construct and GVR's command line car customization)
	if (DisableBodyLookupIni) { injector::MakeNOP(ADDR(0x696645), 5, true); injector::MakeNOP(ADDR(0x68B34E), 5, true); } // bodylookup.ini
	if (DisablePaintLookupIni) { injector::MakeNOP(ADDR(0x69664A), 5, true); injector::MakeNOP(ADDR(0x68B353), 5, true); } // paintlookup.ini
	if (DisableTireLookupIni) { injector::MakeNOP(ADDR(0x69664F), 5, true); injector::MakeNOP(ADDR(0x68B358), 5, true); } // tirelookup.ini
	if (DisableVinylLookupIni) injector::WriteMemoryRaw(ADDR(0x68B69B), (void*)"\x33\xC0\x90\x90\x90", 5, true); // vinyllookup%d.ini: xor eax, eax (not found)

	// Use the drift physics in drift mode like PC, GVR only runs them in its own drift events (DAL 3012 == 5) or with its allowdrift tweak (SuspensionRacer::DoDrifting)
	if (PCDriftPhysics) injector::WriteMemory<BYTE>(ADDR(0x6B2023), 0xEB, true); // jnz -> jmp
	if (DriftOpponents) // AI drift scores, the drift leaderboard lists three AI drifters like PC
	{
		const BYTE AIOpponents[] = { 0x66, 0xC7, 0x46, 0x08, 0x01, 0x00 };
		injector::WriteMemoryRaw(DRIFTSCORING_CTOR_AIOPPONENTS, (void*)AIOpponents, sizeof(AIOpponents), true);
	}
	InstallDriftScoring();
	if (DriftOpponents || PlayerName) // Lua's Game.DriftResetScore resets the drift scoring every drift event like PC: new AI drifters, the player's current name
		injector::WriteMemory<void*>(LUA_GAME_DRIFTRESETSCORE_PUSH + 1, Game_DriftResetScore, true);
	injector::MakeCALL(GVR_CAROVERRIDE_PARSELINE_CALL, GvrCarOverride_ParseLine_Hook, true); // DisableCarOverrideIni 2 and 3: car_override or the rest
	// Races won by the player's crew members count as the player's wins (GCareer::IsPlayerCrewWinner)
	// Crew races like PC: GVR stubbed GRaceStatus::IsCrewRace, so the results screen and the crew perks ignored the player's crew
	if (CrewRaceFix) GRaceStatus_CrewRaceFix_Install();
	if (CrewMemberWinFix)
	{
		injector::MakeCALL(GCAREER_ISPLAYERCREWWINNER_CALL_GETDIDPLAYERSCREWWIN, GCareer_IsPlayerCrewWinner_Hook, true);
		injector::MakeCALL(GCAREER_ISPLAYERCREWWINNER_CALL_GETPLAYERWON, GCareer_IsPlayerCrewWinner_Hook, true);
		injector::MakeCALL(GCAREER_ISPLAYERCREWWINNER_CALL_GETDYNAOUTROMOVIE, GCareer_IsPlayerCrewWinner_Hook, true);
		injector::MakeCALL(GCAREER_ISPLAYERCREWWINNER_CALL_GETDYNAOUTRONIS, GCareer_IsPlayerCrewWinner_Hook, true);
	}
	if (GVRPlayerCarClass) injector::MakeCALL(PVEHICLE_LOADCAROVERRIDES_CALL, GvrLoadCarOverrides_Hook, true); // The player's caroverride ini without -car
	if (ACDriftGoalScores) injector::WriteMemory<void*>(LUA_GAME_PRECALCULATEDRIFTOPPONENTSCORES_PUSH + 1, Game_PrecalculateDriftOpponentScores_Hook, true); // Arcade Career: AI scores from the points goal

	// --- Input ---

	// Restore the PC keyboard defaults GVR removed: F12 for screenshots and Esc for the pause menu (default action bindings, copied to the device by GameDevice::GameDevice)
	if (PCKeyboardDefaults)
	{
		DefaultActionBinding* Defaults = (DefaultActionBinding*)_DefaultActionBindings;
		injector::WriteMemory<int>(&Defaults[ACTION_HUDACTION_SCREENSHOT].Keyboard[0][0], 1, true);
		injector::WriteMemory<int>(&Defaults[ACTION_HUDACTION_SCREENSHOT].Keyboard[0][1], DIK_F12, true);
		injector::WriteMemory<int>(&Defaults[ACTION_HUDACTION_PAUSEREQUEST].Keyboard[0][0], 1, true);
		injector::WriteMemory<int>(&Defaults[ACTION_HUDACTION_PAUSEREQUEST].Keyboard[0][1], DIK_ESCAPE, true);
	}

	// Set the PC default joystick bindings, GVR replaced the function with an empty one and removed it from the device init
	if (PCJoystickDefaults)
	{
		injector::MakeJMP(ADDR(0x63211C), GameDevice_InitJoystickCodeCave, true); // GameDevice::GameDevice joystick loop
		injector::MakeCALL(ADDR(0x4874DA), GameDevice_SetJoystickDefaultBindings, true); // Options reset
		injector::MakeCALL(ADDR(0x56E7A9), GameDevice_SetJoystickDefaultBindings, true); // Controller config: restore defaults
	}

	if (AssignControls) GameDevice_AssignControls_Install();
	if (SaveControlsToIni) SaveControlsToIni_Install();

	// --- HUD ---

	// Show the profile name instead of the GVR cabinet name ("NEED CAB NUM")
	if (PlayerName)
	{
		HookReferences(hb_GetPlayerName, ADDR(0x6405B0), GetPlayerName_Hook, GetPlayerName_Calls);
		injector::MakeCALL(DRIFTSCORING_RESET_ADDPLAYER_CALL, DriftScoring_AddPlayer_Hook, true); // The drift leaderboard's player
	}

	if (PCFNGsEnabled)
	{
		injector::WriteMemory<void*>(_LoaderFEngPackage_Slot, LoaderFEngPackage_Hook, true); // <name>_PC.fng packages take the place of GVR's
		injector::WriteMemory<void*>(_UnloaderFEngPackage_Slot, UnloaderFEngPackage_Hook, true); // Forgets unloaded packages, so the PC/GVR choice can change between races
		// GVR's objects the PC package doesn't have: hidden stand-ins, as GVR's code uses them without checking
		hb_FEPackage_FindObjectByHash.fun = injector::MakeCALL(FENGFINDOBJECT_FINDOBJECTBYHASH, FEPackage_FindObjectByHash_Hook, true).get();
		injector::MakeCALL(FENGFINDGROUP_FINDOBJECTBYHASH, FEPackage_FindObjectByHash_Hook, true);
		injector::MakeCALL(FENGFINDIMAGE_FINDOBJECTBYHASH, FEPackage_FindObjectByHash_Hook, true);
		// GVR's speedbreaker meter update hides the meter: shown again on the PC HUD
		hb_SpeedBreakerMeter_Update.fun = injector::ReadMemory<decltype(hb_SpeedBreakerMeter_Update.fun)>(SPEEDBREAKERMETER_VTABLE_UPDATE, true);
		injector::WriteMemory(SPEEDBREAKERMETER_VTABLE_UPDATE, SpeedBreakerMeter_Update_Hook, true);
		// GVR removed the speedbreaker charge (DAL 2008): the PC HUD's meter fills again
		hb_DALVehicle_GetFloat.fun = injector::ReadMemory<decltype(hb_DALVehicle_GetFloat.fun)>(DALVEHICLE_VTABLE_GETFLOAT, true);
		injector::WriteMemory(DALVEHICLE_VTABLE_GETFLOAT, DALVehicle_GetFloat_Hook, true);
		// GVR's leaderboard update hides the leaderboard: shown again on the PC HUD
		hb_LeaderBoard_Update.fun = injector::ReadMemory<decltype(hb_LeaderBoard_Update.fun)>(LEADERBOARD_VTABLE_UPDATE, true);
		injector::WriteMemory(LEADERBOARD_VTABLE_UPDATE, LeaderBoard_Update_Hook, true);
		// GVR's race information never fills the PC HUD's lap / percent header (UNLOCALIZED): PS3's header code after GVR's update
		hb_RaceInformation_Update.fun = injector::ReadMemory<decltype(hb_RaceInformation_Update.fun)>(RACEINFORMATION_VTABLE_UPDATE, true);
		injector::WriteMemory(RACEINFORMATION_VTABLE_UPDATE, RaceInformation_Update_Hook, true);
	}
	if (PCFNGsEnabled && PCHUDTimerFormat != PCHUDTIMER_GVR) // PC's time format on the PC HUD
		for (DWORD Call : TIMER_PRINTTOSTRING_HUD_CALLS) injector::MakeCALL(Call, Timer_PrintToString_HUD_Hook, true);
	if (PCFNGsEnabled && PCHUDTimeColor) // The PC HUD's race time stays blue
		hb_RaceInformation_SetTimeColor.fun = injector::MakeCALL(RACEINFORMATION_UPDATE_SETTIMECOLOR, RaceInformation_SetTimeColor_Hook, true).get();
	if (LocalizedSpeedUnits) // push LANGHASH_SPEEDO_KMH; jmp to the GetLocalizedString call
	{
		injector::WriteMemory<BYTE>(TACHOMETER_UPDATE_KMH, 0x68, true);
		injector::WriteMemory<DWORD>(TACHOMETER_UPDATE_KMH + 1, LANGHASH_SPEEDO_KMH, true);
		injector::WriteMemory<WORD>(TACHOMETER_UPDATE_KMH + 5, 0x05EB, true);
	}
	if (PCFNGsEnabled || GVRGearDisplay) // PC's speed digits, gear letter and shift light on the PC HUD; GVR's gear display shown again in a new race
	{
		hb_Tachometer_Update.fun = injector::ReadMemory<decltype(hb_Tachometer_Update.fun)>(TACHOMETER_VTABLE_UPDATE, true);
		injector::WriteMemory(TACHOMETER_VTABLE_UPDATE, Tachometer_Update_Hook, true);
	}
	if (PCFNGsEnabled) injector::MakeCALL(TACHOMETER_INITIALIZERPMS_FEHASHUPPER, Tachometer_InitializeRpms_FEHashUpper_Hook, true); // The PC HUD's RPM numbers: HUD_RPM_8000_PC, HUD_RPM_10000_PC
	if (MinimapIcons || ScoutTrail) // GVR removed Minimap::UpdateGameplayIcons (event, shop and speedtrap icons) and UpdatePathFinderElements (the scout's trail)
		injector::MakeCALL(MINIMAP_UPDATE_CLEARREMAININGART, Minimap_ClearRemainingArt_Hook, true);
	if (ScoutTrail) hb_Minimap_Minimap.fun = injector::MakeCALL(MINIMAP_CTOR_CALL, Minimap_Minimap_Hook, true).get();
	if (MinimapFinishLine) // PC's finish line icon in races without GVR's checkpoint banners
	{
		injector::MakeCALL(MINIMAP_UPDATE_RACEELEMENTS_CALL, Minimap_UpdateRaceElements_Hook, true);
		injector::MakeCALL(MINIMAP_GETNUMGVRBANNERS_CALL, Minimap_GetNumGVRBanners_Hook, true);
	}
	if (MinimapRacerColor) injector::WriteMemory<DWORD>(MINIMAP_AIRACER_COLOR, MINIMAP_AIRACER_COLOR_PC, true); // Orange opponents like PC, GVR made them grey
	if (GVRGearDisplay) // GVR's gear display and automatic/manual HUD follow the player's Transmission option, not the cabinet's shifter setting
	{
		for (DWORD Call : { TACHOMETER_UPDATE_TRANSMISSION_ATOI_1, TACHOMETER_UPDATE_TRANSMISSION_ATOI_2, TACHOMETER_UPDATE_TRANSMISSION_ATOI_3 })
		{
			injector::MakeCALL(Call, Tachometer_GetTransmission, true);
			injector::MakeNOP(Call + 5, 1, true);
		}
	}
	if (GVRManualTachometer) // GVR's manual tachometer (gear, RPM meter, redline) with automatic too, like PC
	{
		for (DWORD Call : { TACHOMETER_UPDATE_TRANSMISSION_ATOI_1, TACHOMETER_UPDATE_TRANSMISSION_ATOI_3 })
		{
			injector::MakeCALL(Call, Tachometer_GetManualLook, true);
			injector::MakeNOP(Call + 5, 1, true);
		}
	}
	// Don't show the GVR time left counter (GVR_TIMELEFT) (HUD race timers update)
	if (HideGVRTimer) GVRRaceLogicPatches.Record(ADDR(0x57F917), 5, [] { injector::MakeJMP(ADDR(0x57F917), ADDR(0x57FB19), true); }); // Shown in Arcade Career races with GVR's race logic

	// PS3's boot sequence: loading_boot.fng while GLOBALB loads (InitializeEverything), PS3's boot flow states (PCBootFlowStateManager::AddPlatformStates)
	if (UseConsoleBootSequence)
	{
		injector::MakeCALL(BOOTLOADINGSCREEN_CALL, BootLoadingScreen_Hook, true);
		injector::WriteMemory<void*>(BOOTFLOW_ADDPLATFORMSTATES_VTABLE, PCBootFlowStateManager_AddPlatformStates_Hook, true);
	}
	// FNG objects for consoles instead of the PC ones (cFEngGameInterface::PackageWasLoaded: PS3's FEngHidePCObjects in place of FEngHideConsoleObjects)
	if (UseConsoleFEngObjects) injector::WriteMemory<void*>(FENGHIDECONSOLEOBJECTS_CALLBACK_VTABLE, FEngHidePCObjects_Callback, true);

	// Set up GVR's loading screen texts (LOADING_TEXT, "GLOBALVR PRESENTS") only on screens that have them: PC's don't and crashed (LoadingScreenBase::LoadingScreenBase)
	injector::MakeJMP(LOADINGSCREENBASE_TEXTS, LoadingScreenBase_TextsCodeCave, true);

	// Loading screens: PC's (Loading_Tips.fng, Loading.fng) everywhere or outside Arcade Career and -race/-career, and GVR's picked for every load
	if (LoadingScreens != LOADINGSCREENS_GVR || GVRLoadingScreenPick == GVRLOADINGSCREENPICK_EVERY_LOAD)
		injector::MakeCALL(ELOADINGSCREENON_PICKTIP_CALL, ELoadingScreenOn_PickTip_Hook, true);
	// Loading screen while a scene loads, like PC (NISActivity::Load)
	if (NISLoadingScreen) injector::MakeNOP(NISACTIVITY_LOAD_FORCEFE_JZ, 2, true);
	// GVR loads UNIQUEBOOTTEXTURES.BIN as a front end file, so the first front end unload took GVR's loading pictures away (GVR goes straight to a race and never unloads the front end): keep it for the whole session
	if (KeepUniqueBootTexturesLoaded && LoadingScreens != LOADINGSCREENS_PC) injector::WriteMemory<BYTE>(UNIQUEBOOTTEXTURES_TYPE_PUSH, RESOURCE_FILE_GLOBAL, true);
	if (LoadingScreens != LOADINGSCREENS_PC && GVRLoadingScreenPick == GVRLOADINGSCREENPICK_EVERY_LOAD)
		injector::WriteMemory<BYTE>(UNIQUEBOOTTEXTURES_FILTER_JNZ, 0xEB, true); // jnz -> jmp: every texture of UNIQUEBOOTTEXTURES, not only the boot pick's
	if (LoadingScreens != LOADINGSCREENS_GVR)
	{
		// The engine draws GVR's picture and loading bar over everything: not with PC's screens
		for (DWORD Call : { GVRLOADINGSCREEN_BOOT_RENDER_CALL, GVRLOADINGSCREEN_RENDER_CALL }) injector::MakeCALL(Call, GVRLoadingScreen_Render_Hook, true);
		for (DWORD Call : { GVRLOADINGBAR_BOOT_RENDER_CALL, GVRLOADINGBAR_RENDER_CALL, GVRLOADINGBAR_RENDER_MAIN_CALL }) injector::MakeCALL(Call, GVRLoadingBar_Render_Hook, true);
	}
	// GVR's _wide loading screens and boot loading bar place: the cabinet's -width with FixHUD = 0, the widescreen option with FixHUD = 1 and 2 (a display option, -race too)
	{
		for (auto [Check, Wide, Narrow] : { std::tuple<DWORD, DWORD, DWORD>{ GVRLOADINGSCREEN_WIDE_CHECK, GVRLOADINGSCREEN_WIDE, GVRLOADINGSCREEN_NARROW },
#ifndef CARBONRELEASE_JUNE // The June exe only has one place for the bar
			{ GVRLOADINGBAR_WIDE_CHECK, GVRLOADINGBAR_WIDE, GVRLOADINGBAR_NARROW }
#endif
			})
		{
			// call IsLoadingScreenWide; test al, al; jz Narrow; jmp Wide
			injector::MakeCALL(Check, IsLoadingScreenWide, true);
			injector::WriteMemory<WORD>(Check + 5, 0xC084, true);
			injector::WriteMemory<WORD>(Check + 7, 0x840F, true);
			injector::WriteMemory<DWORD>(Check + 9, Narrow - (Check + 13), true);
			injector::MakeJMP(Check + 13, Wide, true);
		}
	}

	if (FreeRoamLoadingFix)
	{
		// Count a destroyed loading screen as faded out, free roam pops it before it fades and the game waited for it forever (LoadingScreenBase::~LoadingScreenBase)
		hb_LoadingScreenBase_Destructor.fun = injector::MakeCALL(ADDR(0x58E073), LoadingScreenBase_Destructor_Hook, true).get();
		injector::MakeCALL(ADDR(0x58E2CE), LoadingScreenBase_Destructor_Hook, true);
		injector::MakeCALL(ADDR(0x58E45D), LoadingScreenBase_Destructor_Hook, true);
	}

	// Wingman and wingman target icons above cars, drafting slipstream effect, BOSS icon over the game's bosses (DrawCar::OnService)
	if (WingmanIcons != WINGMANICONS_GVR || BossIcon != BOSSICON_GVR)
	{
		hb_DrawCar_OnService.fun = injector::ReadMemory<decltype(hb_DrawCar_OnService.fun)>(ADDR(0x8E5FCC), true);
		injector::WriteMemory(ADDR(0x8E5FCC), DrawCar_OnService_Hook, true);
		injector::WriteMemory(ADDR(0x8E60BC), DrawCar_OnService_Hook, true);
		injector::MakeCALL(ADDR(0x6BA3AC), DrawCar_OnService_Hook, true);
	}

	// Restore the crew meter (activate crew button) and split time HUD features GVR removed (FEngHud::DetermineHudFeatures)
	if (PCHUDHurryTimer) injector::MakeCALL(TIMEEXTENSION_UPDATE_RACETIME_CALL, TimeExtension_Update_GetRaceTime_Hook, true); // and the HURRY flasher in Arcade Career races (feature below)
	if (CrewMeterAndSplitTimes || PCHUDHurryTimer || DebugLogEnabled) hb_FEngHud_DetermineHudFeatures.fun = injector::MakeCALL(ADDR(0x58D8EB), FEngHud_DetermineHudFeatures_Hook, true).get();
	if (CrewMeterAndSplitTimes)
	{
		injector::WriteMemory<void*>(SPLITTIME_VTABLE_UPDATE, SplitTime_Update, true); // GVR emptied SplitTime::Update
		for (DWORD Call : FEngHud_SetHudFeatures_Calls) injector::MakeCALL(Call, FEngHud_SetHudFeatures_Hook, true); // and doesn't toggle it
	}
	// Arcade Career on the PC HUD: GVR's checkpoint time awards show EA's TIME BONUS / NEXT CHECKPOINT flashers, with GVR's time left
	if (PCHUDTimeBonus)
	{
		injector::MakeCALL(GVRCHECKPOINT_AWARD_SOUND_CALL, GvrCheckpointAward_Stub, true);
		injector::MakeCALL(TIMEEXTENSION_RACETIME_CALL, TimeExtension_GetRaceTime_Hook, true);
		// Flasher priorities 3 (TIME BONUS) and 2 (NEXT CHECKPOINT) -> 4 and 3: drift's looping score text (priority 2, DriftScoring::UpdateScore) took NEXT CHECKPOINT's queued slot
		// while TIME BONUS played, so it never showed. Higher priorities keep it queued, TIME BONUS still first.
		injector::WriteMemory<BYTE>(TIMEEXTENSION_TIMEBONUS_PRIORITY, 4, true);
		injector::WriteMemory<BYTE>(TIMEEXTENSION_CHECKPOINT_PRIORITY, 3, true);
	}
	// The NEXT CHECKPOINT flasher counts down (vanilla keeps the time it appeared with). In drift events on the PC HUD, TIME BONUS / NEXT CHECKPOINT
	// move down off the SPEED BONUS meter and drift's messages wait for them.
	if (CrewMeterAndSplitTimes == CREWMETER_LIVE_NEXT_CHECKPOINT)
	{
		hb_GenericMessage_Update.fun = injector::ReadMemory<decltype(hb_GenericMessage_Update.fun)>(GENERICMESSAGE_VTABLE_UPDATE, true);
		injector::WriteMemory(GENERICMESSAGE_VTABLE_UPDATE, GenericMessage_Update_Hook, true);
		hb_GenericMessage_Request.fun = injector::ReadMemory<decltype(hb_GenericMessage_Request.fun)>(GENERICMESSAGE_VTABLE_REQUEST, true);
		injector::WriteMemory(GENERICMESSAGE_VTABLE_REQUEST, GenericMessage_Request_Hook, true);
	}
	if (DebugLogEnabled) injector::WriteMemory<void*>(LUA_HUD_SHOWTIMEEXTENSION_PUSH + 1, HUD_ShowTimeExtension_Log, true); // TEMPORARY

#ifndef CARBONRELEASE_JUNE // The June exe doesn't have it
	// Don't show GVR's motion cabinet prompt (GVR_MOTIONDISABLED) when the seat motion is off (GVR HUD update: show it with false)
	if (HideMotionPrompt) injector::WriteMemory<BYTE>(ADDR(0x58864D), 0, true);
#endif

	// "Use NOS" hint (GVR_NOS_READY): off, or only for cars with NOS (GVR HUD update, the racing check before the 40 second timer)
	if (NOSHint != NOSHINT_ALWAYS) hb_HUD_IsRacing.fun = injector::MakeCALL(ADDR(0x588A3E), HUD_NOSHint_IsRacing_Hook, true).get();

	// Don't fly in the race progress (%_COMPLETED) at 90% (Tachometer update: always take the "below 90%" branch)
	if (HideProgressFlyIn) injector::WriteMemory<BYTE>(ADDR(0x57EC52), 0xEB, true);

	// --- Profile ---

	// Enable memory card support like PC, GVR leaves it disabled so the profile create/load flow and saving are skipped (FEMemcardStateManager::Start)
	if (EnableMemcard) injector::WriteMemory<int>(_IsMemcardEnabled, 1, true);

	// Save profiles to Documents\<SaveFolder> (NFS Carbon Arcade) instead of Documents\NFS Carbon, the save formats aren't compatible with PC (PCMemcardManager::OnBootupCheckDone)
	if (EnableMemcard) injector::MakeCALL(ADDR(0x6D01D6), GetSaveFolderName_Hook, true);

	if (EnableMemcard && ProfileFixes)
	{
		// No 10 profile limit: the load list shows every profile instead of the "too many saves" dialog, and new profiles can be made.
		injector::WriteMemory<BYTE>(MEMCARD_LOAD_TOO_MANY_CHECK, 0xEB, true); // jbe -> jmp
		injector::MakeNOP(MEMCARD_CREATE_TOO_MANY_CHECK, 2, true); // jnb

		// Delete profiles from the load list (gEnableAliasDelete, button 5)
		injector::WriteMemory<bool>(_gEnableAliasDelete, true, true);

		// Load profiles edited by other tools: no data checksums on load (Realmc signature, the game's MD5), the build tag is still checked; saving is unchanged
		injector::MakeNOP(MEMCARD_LOAD_DATA_SIGNATURE_CHECK, 2, true); // jnz
		injector::WriteMemory<void*>(_PCMemcardManager_CheckLoadedData_VTableSlot, PCMemcardManager_CheckLoadedData_Hook, true);
	}

	// A deleted profile's Arcade Career progress file (ArcadeCareer.ini) goes first, so the game can delete the folder (MemcardManager::Delete)
	if (EnableMemcard) for (DWORD Slot : _MemcardManager_Delete_VTableSlots) injector::WriteMemory<void*>(Slot, MemcardManager_Delete_Hook, true);

	// Keep the save icon on the screen long enough to see it (Autosave_Overlay.fng)
	if (AutosaveIconDuration > 0.0f)
	{
		for (DWORD Call : _FEMemcard_ShowAutosaveIcon_Calls) injector::MakeCALL(Call, FEMemcardStateManager_ShowAutosaveIcon_Hook, true);
		injector::MakeCALL(FEMEMCARD_ONSAVEDONE_HIDEICON_CALL, FEMemcardStateManager_HideAutosaveIcon_Hook, true);
		for (DWORD Slot : _MemcardManager_Update_VTableSlots) injector::WriteMemory<void*>(Slot, MemcardManager_Update_Hook, true);
	}

	// Fix random crash/quit when loading a profile: give binary save blocks a stable key (their name hash) instead of uninitialized memory (MemcardManager::AddBinarySavable)
	if (ProfileLoadCrashFix)
	{
		hb_MemcardManager_AddBinarySavable.fun = injector::MakeCALL(ADDR(0x53F1B1), MemcardManager_AddBinarySavable_Hook, true).get();
		injector::MakeCALL(ADDR(0x53F20D), MemcardManager_AddBinarySavable_Hook, true); // FEPlayerCarDB
		injector::MakeCALL(ADDR(0x53F29D), MemcardManager_AddBinarySavable_Hook, true); // GameplayData
		injector::MakeCALL(ADDR(0x53F34D), MemcardManager_AddBinarySavable_Hook, true); // RaceData
	}

	// Don't unlock everything by default like PC, GVR sets it so the career menu shows Resume Career before the career is started, among other things (UnlockAllThings)
	if (!UnlockAllThings)
	{
		injector::WriteMemory<BYTE>(_UnlockAllThings, 0, true);
		if (!UnlockAllCars) injector::MakeJMP(DALFEVEHICLE_ISCARUNLOCKED_CASE, DALFeVehicle_GetIsCarUnlockedCodeCave, true); // GVR replaced the car unlock check with "unlocked", UnlockAllCars keeps it
	}

	// Collector's Edition: bonus cars, challenge series events, vinyls and starting cash (with ForceCollectorsEdition, or if InGameC.bun is there)
	if (ForceCollectorsEdition || (!HasRaceArgument && HasCollectorsEditionFile())) injector::WriteMemory<BYTE>(_IsCollectorsEdition, 1, true);

	hb_GManager_RefreshRandomEncounterIcons.fun = injector::MakeCALL(ADDR(0x63C710), GManager_RefreshRandomEncounterIcons_Hook, true).get(); // Temporary diagnostic, encounter finish lines

	// Debug car customize in the main menu, CAR(DEBUG) (FEDebugCarStateManager, UI_DebugCarCustomize.fng): the debug build's switch, everything else is still in the game
	if (DebugCarCustomize)
	{
		injector::WriteMemory<BYTE>(_EnableDebugCarCustomize, 1, true);
		FEManager_OnPadButton_Original = injector::ReadMemory<decltype(FEManager_OnPadButton_Original)>(_FEManager_vtable + 0x8, true);
		injector::WriteMemory<void*>(_FEManager_vtable + 0x8, FEManager_OnPadButton_Hook, true); // FEManager vtable, PAD_BUTTON0 toggles the help list
		hb_FEString_GetLabelString.fun = injector::MakeCALL(ADDR(0x53B26A), FEString_GetLabelString_Hook, true).get(); // FEString label text, the title keeps its FNG text
		hb_FEString_GetUnlocalizedString.fun = injector::MakeCALL(ADDR(0x53B2A5), FEString_GetUnlocalizedString_Hook, true).get();
	}

	if (DefaultCarStable)
	{
		// Build the default car stable for new profiles like PC (UserProfile::Default doesn't call FEPlayerCarDB::Default)
		hb_UserProfile_DefaultQuickRaceSettings.fun = injector::MakeCALL(ADDR(0x4A2D73), UserProfile_DefaultQuickRaceSettings_Hook, true).get();

		// Make sure the default car (DAL 7008) exists in the stable, it's used when starting the career prologue
		HookReferences(hb_FEPlayerCarDB_GetDefaultCar, ADDR(0x4845C0), FEPlayerCarDB_GetDefaultCar_Hook, FEPlayerCarDB_GetDefaultCar_Calls);
	}

	// --- Video settings ---

	// Keep user files (saves, settings file) in a folder of the game folder (PCMemcardManager, SHGetFolderPathA)
	if (!GetCustomUserFilesDirectory().empty())
	{
		hb_SHGetFolderPathA.fun = injector::ReadMemory<decltype(hb_SHGetFolderPathA.fun)>(ADDR(0x8A83E8), true);
		injector::WriteMemory<void*>(ADDR(0x8A83E8), SHGetFolderPathA_Hook, true);
	}

	// Camera shake (Camera::ApplyNoise), GVR removed it
	if (CameraShake > 0.0f) CameraShake_Install();

	// GVR sets the car volume to 40% and the sound effects volume to 60% the first time SFXCTL_MasterVol::UpdateParams (0x4D9BC0) runs, over your own
	if (KeepVolumeOptions) injector::WriteMemory<bool>(_SFXCTL_MasterVol_VolumesSet, true, true);

	// Debug world and watch car cameras, started with the game's own CAMERAACTION_DEBUG like the dev builds (CDActionDebug, CDActionDebugWatchCar)
	if (DebugCameras != DEBUGCAMERAS_OFF) DebugCameras_Install();
	if (DebugCameras == DEBUGCAMERAS_WATCHCARHUD) WatchCarHUD_Install(); // The HUD shows the watched car's minimap, speed, revs, position etc.

	// Online exclusive reward cards, with a cheat code or from the start: EA's servers are gone
	if (OnlineRewardCards != ONLINEREWARDCARDS_OFF) OnlineRewardCards_Install();

	// Event ID of the selected event in the world map's top right corner: WorldMapMain.fng, EVENT_ID.
	if (ShowEventID)
	{
		HookReferences(hb_WorldMap_SetInfoGroupData, ADDR(0x55F7C0), WorldMap_SetInfoGroupData_Hook, WorldMap_SetInfoGroupData_Calls);
		injector::MakeJMP(WORLDMAP_SETINFOGROUPDATA_TRACKMAP, WorldMap_SetInfoGroupData_EventIDCodeCave, true);
	}

	// Screenshots: folder ([Misc] ScreenshotLocation), format ([Misc] ScreenshotFormat) and time between them ([Misc] ScreenshotDelay) (SaveScreenshot)
	if (ScreenshotLocation != SCREENSHOTLOCATION_GAME || ScreenshotFormat != SCREENSHOTFORMAT_JPG || ScreenshotDelay > 0) injector::MakeJMP(SAVESCREENSHOT, SaveScreenshot_Hook, true);

	// Strings the language files lack (OPTION_VIDEO_*, GVR_*): the language file's string if it has the key, the built-in or game file text otherwise
	if (BetterVideoOptions || ArcadeCareerEnabled) HookReferences(hb_GetLocalizedString, ADDR(0x5267B0), GetLocalizedString_Hook, GetLocalizedString_Calls);

	// Car loads finish when their geometry pack was already loaded (stuck loading screen)
	if (CarLoaderHangFix) injector::MakeCALL(CARLOADER_LOADSOLIDPACK_CALL, CarLoader_LoadSolidPack_Hook, true);
	if (CarUnloadCrashFix) injector::MakeCALL(CARLOADER_UNLOAD_CALL_UNLOADRIDEINFO, CarLoader_Unload_UnloadRideInfo_Hook, true);

	// Car select categories like PS3 and PC: one category at a time with its icon and title, opening on the current car's
	if (CarSelectFilters)
		for (DWORD Call : CARSELECT_INITFILTER_CALLS) injector::MakeCALL(Call, FECarSelectStateManager_InitFilter_Hook, true);

	// Car select categories in both directions (pad up and down), with Arcade Presets, the Debug, crew member and Mazda car lot categories when on
	if ((ArcadeCareerEnabled && (ACArcadePresets || ACCarSelection > 0)) || CarSelectDebugCategory || CarSelectCrewCategory || CarSelectCarLotCategory)
	{
		injector::WriteMemory<void*>(_FECarSelectStateManager_HandlePadUpSlot, FECarSelectStateManager_HandlePadUp_Hook, true);
		injector::WriteMemory<void*>(_FECarSelectStateManager_HandlePadDownSlot, FECarSelectStateManager_HandlePadDown_Hook, true);
	}

	// Arcade Presets: Arcade Career's unlocked preset cars as a car select category, a list of their own outside the car stable
	if (ArcadeCareerEnabled && (ACArcadePresets || ACCarSelection > 0)) // CarSelection lists the event area's cars there
	{
		injector::MakeJMP(_FEPlayerCarDB_GetCarRecordByHandle, FEPlayerCarDB_GetCarRecordByHandle_Hook, true);
		for (DWORD Call : FEPLAYERCARDB_BUILDRIDEFORPLAYER_CALLS) injector::MakeCALL(Call, FEPlayerCarDB_BuildRideForPlayer_Hook, true);
		injector::MakeCALL(DALFEVEHICLE_GETNAMEHASH_CALL, DALFeVehicle_GetNameHash_Hook, true);
		injector::MakeCALL(DALFEVEHICLE_GETCOST_CALL, DALFeVehicle_GetCost_Hook, true);
		injector::MakeCALL(DALFEVEHICLE_GETCLASSVALUE_CALL, DALFeVehicle_GetClassValue_Hook, true);
		injector::MakeCALL(DALFEVEHICLE_ISSTOCKPHYSICS_CALL, FECarRecord_IsStockPhysics_Hook, true);
		injector::WriteMemory<void*>(_FECarSelectStateManager_BuildCarListSlot, FECarSelectStateManager_BuildCarList_Hook, true);
		injector::MakeCALL(FECARSELECT_BUILDCARLIST_GETCARHANDLE, FECarSelect_GetCarHandle_Hook, true);
		injector::MakeJMP(_FEPlayerCarDB_GetCustomizationRecordByHandle, FEPlayerCarDB_GetCustomizationRecordByHandle_Hook, true);
		for (DWORD Call : GETCUSTOMIZATIONRECORD_CALLS) injector::MakeCALL(Call, GetCustomizationRecord_Hook, true);
		for (DWORD Call : FECUSTOMIZATIONRECORD_WRITETOGAME_CALLS) injector::MakeCALL(Call, FECustomizationRecord_WriteToGame_Hook, true);
		injector::MakeCALL(FEPLAYERCARDB_WRITERECORDINTOPHYSICS_CALL, FEPlayerCarDB_WriteRecordIntoPhysics_Hook, true);
		for (DWORD Slot : _MemcardManager_InitSaveDataSlots) injector::WriteMemory<void*>(Slot, MemcardManager_InitSaveData_Hook, true);
		injector::MakeCALL(FECARSELECT_BUILDCARLIST_REFRESHFILTERINFO, FeCarSelect_RefreshFilterInfo_Hook, true);
	}

	// Arcade Career: GVR's career events (GvrTuning\CarbonCareer.txt) as a main menu mode in the Challenge Series screen
	if (ArcadeCareerEnabled)
	{
		hb_MainMenu_AddOption.fun = injector::MakeCALL(ADDR(0x59EA26), MainMenu_AddOption_Hook, true).get(); // FeMainMenu::AddOptions, after Career
		hb_MainStateManager_HandleOptionSelected.fun = injector::ReadMemory<decltype(hb_MainStateManager_HandleOptionSelected.fun)>(ADDR(0x8C5334), true);
		injector::WriteMemory<void*>(ADDR(0x8C5334), MainStateManager_HandleOptionSelected_Hook, true); // FEMainStateManager vtable
		injector::MakeCALL(MAINSTATEMANAGER_START_CHALLENGERETURN_ADDOPTION, MainStateManager_AddChallengeReturnOption_Hook, true);
		hb_FeChallengeSeries_RefreshChallengeList.fun = injector::MakeCALL(ADDR(0x5BF67B), FeChallengeSeries_RefreshChallengeList_Hook, true).get(); // FeChallengeSeries::Setup
		hb_FeChallengeSeries_RefreshHeader.fun = injector::ReadMemory<decltype(hb_FeChallengeSeries_RefreshHeader.fun)>(ADDR(0x8C7DFC), true);
		injector::WriteMemory<void*>(ADDR(0x8C7DFC), FeChallengeSeries_RefreshHeader_Hook, true); // FeChallengeSeries vtable: info panel (car type, stage, car, status), medal images, arrows, frame colors
		hb_ChallengeSlot_Update.fun = injector::ReadMemory<decltype(hb_ChallengeSlot_Update.fun)>(_ChallengeSlot_Update, true);
		injector::WriteMemory<void*>(_ChallengeSlot_Update, ChallengeSlot_Update_Hook, true); // Completed tiles and stars without the tier colors
		injector::MakeCALL(GVRSECTIONLIST_UPDATE_CALL, GvrSectionList_Update_Hook, true); // PreloadSections.bin only for the race it was preloaded for
		// Year 1/2 sub menu (FeMainMenu_Sub.fng) in the Challenge Series state manager
		hb_FeMainMenuSub_Factory.fun = injector::ReadMemory<decltype(hb_FeMainMenuSub_Factory.fun)>(_FeMainMenuSub_Factory, true);
		injector::WriteMemory<void*>(_FeMainMenuSub_Factory, FeMainMenuSub_Factory_Hook, true);
		hb_ChallengeStateManager_Start.fun = injector::ReadMemory<decltype(hb_ChallengeStateManager_Start.fun)>(FECHALLENGESTATEMANAGER_START, true);
		injector::WriteMemory<void*>(FECHALLENGESTATEMANAGER_START, ChallengeStateManager_Start_Hook, true);
		hb_ChallengeStateManager_HandleIsGameMode.fun = injector::ReadMemory<decltype(hb_ChallengeStateManager_HandleIsGameMode.fun)>(FECHALLENGESTATEMANAGER_HANDLEISGAMEMODE, true);
		injector::WriteMemory<void*>(FECHALLENGESTATEMANAGER_HANDLEISGAMEMODE, ChallengeStateManager_HandleIsGameMode_Hook, true);
		hb_ChallengeStateManager_HandleOptionSelected.fun = injector::ReadMemory<decltype(hb_ChallengeStateManager_HandleOptionSelected.fun)>(FECHALLENGESTATEMANAGER_HANDLEOPTIONSELECTED, true);
		injector::WriteMemory<void*>(FECHALLENGESTATEMANAGER_HANDLEOPTIONSELECTED, ChallengeStateManager_HandleOptionSelected_Hook, true);
		hb_ChallengeStateManager_HandlePadBack.fun = injector::ReadMemory<decltype(hb_ChallengeStateManager_HandlePadBack.fun)>(FECHALLENGESTATEMANAGER_HANDLEPADBACK, true);
		injector::WriteMemory<void*>(FECHALLENGESTATEMANAGER_HANDLEPADBACK, ChallengeStateManager_HandlePadBack_Hook, true);
		hb_ChallengeStateManager_HandleShowDialog.fun = injector::ReadMemory<decltype(hb_ChallengeStateManager_HandleShowDialog.fun)>(FECHALLENGESTATEMANAGER_HANDLESHOWDIALOG, true); // Locked year dialog
		injector::WriteMemory<void*>(FECHALLENGESTATEMANAGER_HANDLESHOWDIALOG, ChallengeStateManager_HandleShowDialog_Hook, true);
		hb_ChallengeStateManager_HandleButtonPressed.fun = injector::ReadMemory<decltype(hb_ChallengeStateManager_HandleButtonPressed.fun)>(FECHALLENGESTATEMANAGER_HANDLEBUTTONPRESSED, true);
		injector::WriteMemory<void*>(FECHALLENGESTATEMANAGER_HANDLEBUTTONPRESSED, ChallengeStateManager_HandleButtonPressed_Hook, true);
		hb_ChallengeStateManager_HandleChildFlowDone.fun = injector::ReadMemory<decltype(hb_ChallengeStateManager_HandleChildFlowDone.fun)>(FECHALLENGESTATEMANAGER_HANDLECHILDFLOWDONE, true);
		injector::WriteMemory<void*>(FECHALLENGESTATEMANAGER_HANDLECHILDFLOWDONE, ChallengeStateManager_HandleChildFlowDone_Hook, true);
		hb_ChallengeStateManager_StartRace.fun = injector::MakeCALL(ADDR(0x5A5CCD), ChallengeStateManager_StartRace_Hook, true).get(); // FEChallengeStateManager::HandleStateChange
		hb_RaceStarter_SetPlayerCar.fun = injector::MakeCALL(ADDR(0x707F42), RaceStarter_SetPlayerCar_Hook, true).get(); // Event cars
		injector::MakeCALL(ADDR(0x708114), RaceStarter_SetPlayerCar_Hook, true);
		hb_GvrCheckpoints_SetupTrack.fun = injector::MakeCALL(ADDR(0x5F3ACB), GvrCheckpoints_SetupTrack_Hook, true).get(); // No checkpoints: PC race logic
		hb_RaceStarter_SetStartupRace.fun = injector::MakeCALL(ADDR(0x747935), RaceStarter_SetStartupRace_Hook, true).get(); // RaceStarter::StartRace
		if (ACEventOpponents != ACEVENT_OFF) for (DWORD Call : GRaceParameters_GetOpponentChar_Calls) injector::MakeCALL(Call, GRaceParameters_GetOpponentChar_Hook, true); // More opponents than the race's list
		hb_DALChallenge_GetInt.fun = injector::ReadMemory<decltype(hb_DALChallenge_GetInt.fun)>(ADDR(0x8B16F4), true);
		injector::WriteMemory<void*>(ADDR(0x8B16F4), DALChallenge_GetInt_Hook, true); // DALChallenge vtable
		hb_DALChallenge_GetFloat.fun = injector::ReadMemory<decltype(hb_DALChallenge_GetFloat.fun)>(ADDR(0x8B16E4), true);
		injector::WriteMemory<void*>(ADDR(0x8B16E4), DALChallenge_GetFloat_Hook, true); // DALChallenge vtable
		hb_DALChallenge_GetString.fun = injector::ReadMemory<decltype(hb_DALChallenge_GetString.fun)>(ADDR(0x8B1704), true);
		injector::WriteMemory<void*>(ADDR(0x8B1704), DALChallenge_GetString_Hook, true); // DALChallenge vtable
		hb_DALEvent_GetInt.fun = injector::ReadMemory<decltype(hb_DALEvent_GetInt.fun)>(ADDR(0x8B0C8C), true);
		injector::WriteMemory<void*>(ADDR(0x8B0C8C), DALEvent_GetInt_Hook, true); // DALEvent vtable
		hb_DALEvent_GetFloat.fun = injector::ReadMemory<decltype(hb_DALEvent_GetFloat.fun)>(ADDR(0x8B0C7C), true);
		injector::WriteMemory<void*>(ADDR(0x8B0C7C), DALEvent_GetFloat_Hook, true); // DALEvent vtable
		injector::MakeJMP(ADDR(0x72CD19), SoundAI_WingmanNullCheckCodeCave, true); // Wingman with no voice in Arcade Career races
	}

	if (DebugLogEnabled) hb_EAXSound_Update.fun = injector::MakeCALL(EAXSOUND_UPDATE_CALL, EAXSound_Update_Hook, true).get(); // Vehicle NaN watch
	// Unload the map sections the player left behind like PC, GVR keeps them until the game runs out of memory
	// and the collision grid follows the island (city or canyon) the player is on
	if (TrackStreamerUnloadFix != TRACKSTREAMERUNLOAD_OFF || IslandGridFix) injector::MakeCALL(TRACKSTREAMER_SWITCHZONES_DETERMINESECTIONS_CALL, TrackStreamer_DetermineStreamingSections_Hook, true);
	if (TrackStreamerUnloadFix != TRACKSTREAMERUNLOAD_OFF) injector::WriteMemory<bool*>(TRACKSTREAMER_SWITCHZONES_KEEPSECTIONS, &TrackStreamer_KeepUnneededSections, true);
	// Perfect launch at GO like PC, GVR cut it from PVehicle::Launch
	if (PCPerfectLaunch) PVehicle_PerfectLaunch_Install();
	// No car reset at GO like PC: GVR's Game_SetAllStaging puts every car on the ground again, which resets the engines
	if (NoResetAtGo) PVehicle_NoResetAtGo_Install();
	// AI racers don't brake for the curvature of their path: GVR's cookie trail kinks sideways and reads as sharp corners
	if (NoCurveBraking) AIActionRaceBase_NoCurveBraking_Install();
	// No catch up: AI racers aren't sped up or slowed down by their distance to the player, catch up option or not
	if (NoCatchUp)
	{
		injector::MakeCALL(GRACESTATUS_COMPUTECATCHUPSKILL_CALL, GRaceStatus_ComputeCatchUpSkill_Hook, true);
		injector::MakeCALL(GRACEPARAMETERS_GETCATCHUP_CALL_COMPUTESKILL, GRaceParameters_GetCatchUp_NoCatchUp, true);
	}

	if (CollisionSweepNaNFix)
	{
		injector::MakeJMP(COLLISIONSWEEP_RIGIDBODY, CollisionSweep_RigidBodyCodeCave, true);
		injector::MakeJMP(COLLISIONSWEEP_AI, CollisionSweep_AICodeCave, true);
	}
	if (PositionalAudioNaNFix) hb_EAXSound_PanAngle.fun = injector::MakeCALL(EAXSOUND_PANANGLE_CALL, EAXSound_PanAngle_Hook, true).get();
	if (DoScreenPrintf || DebugLogEnabled) injector::MakeJMP(ADDR(0x640040), Main_DisplayFrame_DisplayDebugScreenPrints, true); // Main_DisplayFrame tail, DisplayDebugScreenPrints
	if (DoScreenPrintf)
	{
		// ScreenPrintf from the PS3 debug build: debug text on ScreenPrintf.fng ([ScreenPrintf] section)
		hb_InitializeEverything_UnloadFrontEndVault.fun = injector::MakeCALL(ADDR(0x652B53), InitializeEverything_UnloadFrontEndVault_Hook, true).get(); // InitScreenPrintf
		injector::WriteMemory<void*>(ADDR(0x8BAF3C), cFEngGameInterface_EndPackageRendering_Hook, true); // cFEngGameInterface vtable, ResetScreenPrintf
		hb_FEString_Render.fun = injector::MakeCALL(ADDR(0x558C49), FEString_Render_Hook, true).get(); // cFEngRender::RenderObject, skips strings whose font texture is gone
		if (ScreenPrintfMovies || ScreenPrintfMovieTime) HookReferences(hb_MoviePlayer_Play, ADDR(0x53EB20), MoviePlayer_Play_Hook, MoviePlayer_Play_Calls); // FMV name, movie timer
		if (ScreenPrintfNIS) HookReferences(hb_CAnimScene_UpdateTime, ADDR(0x44BEC0), CAnimScene_UpdateTime_Hook, CAnimScene_UpdateTime_Calls); // NIS time, scene, camera track, description
		if (ScreenPrintfVehicleSurface)
		{
			hb_LocalPlayer_OnCollision.fun = injector::ReadMemory<decltype(hb_LocalPlayer_OnCollision.fun)>(_LocalPlayer_CollisionListener_vtable, true);
			injector::WriteMemory<void*>(_LocalPlayer_CollisionListener_vtable, LocalPlayer_OnCollision_Hook, true); // LocalPlayer's Sim::Collision::IListener vtable, the collision line
			injector::WriteMemory<void*>(_LocalPlayer2_CollisionListener_vtable, LocalPlayer_OnCollision_Hook, true); // The derived player classes have their own copies
			injector::WriteMemory<void*>(_OnlineLocalPlayer_CollisionListener_vtable, LocalPlayer_OnCollision_Hook, true);
		}
		if (ScreenPrintfFESounds)
		{
			HookReferences(hb_EAXSound_PlayUISoundFX, ADDR(0x4CBDA0), EAXSound_PlayUISoundFX_Hook, EAXSound_PlayUISoundFX_Calls); // Menu sounds
			HookReferences(hb_MenuScreen_BaseNotifySound, ADDR(0x530B80), MenuScreen_BaseNotifySound_Hook, MenuScreen_BaseNotifySound_Calls); // FE messages and their sounds
		}
		if (ScreenPrintfLoadingTime)
		{
			// GameFlowManager::SetState is inlined: each state write becomes "push State; call GameFlowManager_SetState_Stub"
			for (DWORD Site : GameFlowManager_SetState_Sites)
			{
				BYTE* Code = (BYTE*)Site;
				if (Code[0] == 0xC7 && Code[1] == 0x05 && *(DWORD*)(Code + 2) == _GameFlowManagerState) // mov [state], imm32
				{
					injector::WriteMemory<BYTE>(Site, 0x68, true); // push imm32
					injector::WriteMemory<DWORD>(Site + 1, *(DWORD*)(Code + 6), true);
					injector::MakeCALL(Site + 5, GameFlowManager_SetState_Stub, true);
				}
				else if (Code[0] == 0x89 && Code[1] == 0x3D && *(DWORD*)(Code + 2) == _GameFlowManagerState) // mov [state], edi
				{
					injector::WriteMemory<BYTE>(Site, 0x57, true); // push edi
					injector::MakeCALL(Site + 1, GameFlowManager_SetState_Stub, true);
				}
			}
		}
	}

	if (BetterVideoOptions)
	{
		// Save the video settings to HKCU\Software\Electronic Arts\Need for Speed Carbon Arcade (or <user files>\Settings.ini) like PC, GVR removed it (DALOptions::SetInt, eInitEnginePlat)
		DALOptions_InstallIntHooks();
		hb_LoadDisplayConfig.fun = injector::MakeCALL(ADDR(0x6DCDEA), LoadDisplayConfig_Hook, true).get();
		hb_EngineInit_ClampVideoOptions.fun = injector::MakeCALL(ADDR(0x6DD1FD), EngineInit_ClampVideoOptions_Hook, true).get(); // Saved video settings again once the device limits are known
		hb_eRenderFrame_TextureLod.fun = injector::MakeCALL(ADDR(0x6DD973), eRenderFrame_TextureLod_Hook, true).get(); // Texture quality from the world detail like PC
		if (VideoOptionBrightness) hb_eRenderFrame_MouseUpdate.fun = injector::MakeCALL(ADDR(0x6DDBF0), eRenderFrame_MouseUpdate_Hook, true).get(); // Brightness option like PC (exclusive full screen only)

		// List every resolution the display supports instead of GVR's 7 fixed ones, and use the selected one instead of -width/-height or 800x600
		HookReferences(hb_GetScreenSize, ADDR(0x6C7B80), GetScreenSize_Hook, GetScreenSize_Calls);
		hb_GetScreenSize_ResetDevice.fun = injector::MakeCALL(ADDR(0x6DD943), GetScreenSize_ResetDevice_Hook, true).get(); // eRenderFrame, resize the window on device reset
		HookReferences(hb_IncScreenRes, ADDR(0x47D7E0), IncScreenRes_Hook, DALOptions_IncScreenRes_Calls);
		HookReferences(hb_ScreenResOption_UpdateText, ADDR(0x5367B0), ScreenResOption_UpdateText_Hook, nullptr, 0, ScreenResOption_UpdateText_Pointers, _countof(ScreenResOption_UpdateText_Pointers)); // List option vtable

		// Window mode option (full screen, borderless, border, resizable border, borderless full screen with kept or stretched aspect ratio), remember the window position
		// Borderless full screen keeps the aspect ratio by presenting to a centered rectangle (IDirect3DDevice9::Present, hooked once the device exists)
		hb_CreateWindowExA.fun = injector::MakeCALL(ADDR(0x6DD03D), CreateWindowExA_Hook, true).get(); // eInitEnginePlat
		injector::MakeNOP(ADDR(0x6DD03D) + 5, 1, true);
		injector::MakeCALL(ADDR(0x6DD182), ShowGameWindow_Hook, true); // eInitEnginePlat, GVR took the border off here
		injector::MakeNOP(ADDR(0x6DD182) + 5, 1, true);
		hb_ResetDevice.fun = injector::MakeCALL(ADDR(0x6DD968), ResetDevice_Hook, true).get(); // eRenderFrame
		hb_SetupPCVideoBasic_AddResolution.fun = injector::MakeCALL(ADDR(0x56CEDC), SetupPCVideoBasic_AddResolution_Hook, true).get(); // FEOptionsStateManager::SetupPCVideoBasic
		injector::WriteMemory<int*>(ADDR(0x6C6E27) + 3, ScreenModeAvailable, true); // ClampVideoOptions
		injector::WriteMemory<int*>(ADDR(0x6C6E35) + 3, ScreenModeAvailable, true); // ClampVideoOptions
		injector::WriteMemory<int*>(ADDR(0x6DCECD) + 3, ScreenModeRefreshRates, true); // eInitEnginePlat
		injector::WriteMemory<int*>(ADDR(0x6DD94E) + 3, ScreenModeRefreshRates, true); // eRenderFrame

		// Cursor: GVR hid the Windows cursor in full screen (window creation) and on every message (ProcessWindowMessages), hide it over the game window only instead (WM_SETCURSOR) so it shows outside a window
		injector::WriteMemory<BYTE>(ADDR(0x6DD055), 0xEB, true); // jnz -> jmp
		injector::MakeNOP(ADDR(0x6C7352), 7, true); // ShowCursor(FALSE)
		if (CursorMode == CURSOR_OS) injector::MakeCALL(ADDR(0x53AFA3), FEDrawMouseCursor_Hook, true); // No in-game cursor
		else injector::WriteMemory<bool>(_FEMouseCursor_IsHidden, false, true); // GVR starts with the game's cursor hidden; the world map hides and shows it as on PC

		// Add the console video options to the video options: screen scale and position, time of day, widescreen (FEOptionsStateManager::SetupPCVideoBasic)
		hb_SetupPCVideoBasic_AddDalOption.fun = injector::MakeCALL(ADDR(0x56CEE8), SetupPCVideoBasic_AddDalOption_Hook, true).get();
		hb_AddDalOption_AddOption.fun = injector::MakeCALL(ADDR(0x5687B1), AddDalOption_AddOption_Hook, true).get(); // Brightness greyed out outside exclusive full screen

		// Move 0 to 1 sliders (volumes, time of day) by 1% instead of 10% (FeOptionsScreen::AddDalOption)
		injector::WriteMemory<float>(ADDR(0x56842D) + 1, 0.01f, true);
		injector::WriteMemory<float>(ADDR(0x5684F2) + 1, 0.01f, true);
		injector::WriteMemory<float>(ADDR(0x568543) + 1, 0.01f, true);
		injector::WriteMemory<float>(ADDR(0x568584) + 1, 0.01f, true);

		// Make the time of day option work, it has no DAL value (DALOptions::GetFloat, SetFloat, GetDefaultFloat)
		hb_DALOptions_GetFloat.fun = injector::ReadMemory<decltype(hb_DALOptions_GetFloat.fun)>(ADDR(0x8B10D4), true);
		injector::WriteMemory<void*>(ADDR(0x8B10D4), DALOptions_GetFloat_Hook, true); // DALOptions vtable
		hb_DALOptions_SetFloat.fun = injector::ReadMemory<decltype(hb_DALOptions_SetFloat.fun)>(ADDR(0x8B10D8), true);
		injector::WriteMemory<void*>(ADDR(0x8B10D8), DALOptions_SetFloat_Hook, true); // DALOptions vtable
		hb_DALOptions_GetDefaultFloat.fun = injector::ReadMemory<decltype(hb_DALOptions_GetDefaultFloat.fun)>(ADDR(0x8B1100), true);
		injector::WriteMemory<void*>(ADDR(0x8B1100), DALOptions_GetDefaultFloat_Hook, true); // DALOptions vtable

		// Show the slider percent from the minimum, not from 0 (screen position)
		HookReferences(hb_Slider_GetPercent, ADDR(0x5222C0), Slider_GetPercent_Hook, Slider_GetPercent_Calls);

	}

	if (BetterVideoOptions || FixHUD != FIXHUD_OFF)
	{
		// Make the widescreen option work, GVR's DAL 5054 getter always returns false (DALOptions::GetInt). Everything reads it from there:
		// the HUD (FEngHud::SetWideScreenMode, DetermineHudFeatures), HUD popups, the autosave overlay, the loading and splash screens (CURRENT_GEN_WIDESCREEN,
		// XENON_WS_SPLASH_SCREEN), the movies (WS_MOVIE, EA_Bumper_WS) and two more FE screens (0x5531A0, 0x5534D0). PS3's other eIsWidescreen uses
		// are its FE polygon scale (the FE layout here), its PIP polygon (arcade draws PIP_MASK in the HUD) and the projection.
		HookReferences(hb_DALOptions_GetWidescreen, ADDR(0x47D060), DALOptions_GetWidescreen_Hook, DALOptions_GetWidescreen_Calls);

		// Widescreen on by default with the HUD fix for new profiles (UserProfile::Default, OptionsSettings::Default)
		hb_UserProfile_DefaultOptionsSettings.fun = injector::MakeCALL(ADDR(0x4A2D7E), UserProfile_DefaultOptionsSettings_Hook, true).get();

		// Keep the FE and the HUD 4:3 with FixHUD, apply screen scale and position to them (draw FE polygon), and map the mouse through it
		hb_DrawFEPoly.fun = injector::MakeCALL(ADDR(0x52FE41), DrawFEPoly_Hook, true).get(); // FE mouse cursor
		injector::MakeCALL(ADDR(0x6C525F), DrawFEPoly_Hook, true);
		injector::MakeCALL(ADDR(0x6D235A), DrawFEPoly_Hook, true); // With a mask texture
		injector::MakeCALL(AUTOSCULPTRENDER_RENDEREDGELISTS_DRAWFEPOLY, AutoSculptRender_DrawFEPolyNoMask_Hook, true); // Autosculpt glow: screen space
		HookReferences(hb_Mouse_UpdatePosition, ADDR(0x6DDC00), Mouse_UpdatePosition_Hook, Mouse_UpdatePosition_Calls);
		hb_GVRLoadingScreen_PerspectiveFov.fun = injector::MakeCALL(ADDR(0x6CCD0B), GVRLoadingScreen_PerspectiveFov_Hook, true).get(); // GVR loading screen
		injector::WriteMemory<DWORD>(ADDR(0x6CCB88) + 1, 0xFF000000, true); // Clear it to black instead of yellow, the image covered it before
		injector::MakeCALL(ADDR(0x6CD00B), GVRLoadingScreen_PerspectiveFov_Hook, true); // GVR loading bar
	}

	// Rear view mirror and PiP: create their render textures like PC (GVR removed it, so they drew their masks empty), place them like the HUD
	if (RearViewMirrorAndPIP) RvmPip_Install();
	if (GVRHUDNoMirrorAndPIP) RvmPip_InstallGVRHUDLock(); // GVR's HUD: mirror and PiP off, their Interface options greyed out

	// Depth of field with the scene's depth, GVR's blurs everything; the pause screen's background blur
	DepthOfField_Install();
	PhotoMode_Install();

	// Aero_'s HD Content Support
	HDContentSupport_Install();

	// Aero_'s HD Reflections
	HDReflections_Install();

	// Light flares and their reflections with the flare shader, GVR's use a scenery effect
	LightFlares_Install();

	// Headlight beams on the road: PC's eUpdateHeadlightViews, the arcade build's only moves the headlight views out of the world
	if (HeadlightViews != HEADLIGHTVIEWS_OFF)
	{
		injector::MakeCALL(ADDR(0x6DD98B), eUpdateHeadlightViews, true); // eRenderFrame
		hb_eEffect_SetHeadlightParams.fun = injector::MakeCALL(ADDR(0x6DD9DA), eEffect_SetHeadlightParams_Hook, true).get(); // eRenderFrame, and the headlight colours like PS3
	}

	// Hor+ FOV and FOV scaling (eViewPlatInfo::Update), off by default: the game's own projection is used
	if (FixFOV || FOVScaling != FOVSCALING_ORIGINAL || RearViewMirrorAndPIP || (HDReflections && (HDR.AlignmentFix || HDR.RealFrontEndReflections))) // Also gives the PiP its quad's aspect ratio
	{
		hb_eViewPlatInfo_Update.fun = injector::MakeCALL(ADDR(0x6DD9AA), eViewPlatInfo_Update_Hook, true).get(); // eRenderFrame
		hb_UpdateProjMatrix.fun = injector::MakeCALL(ADDR(0x6CC174), UpdateProjMatrix_Hook, true).get();
		injector::MakeCALL(ADDR(0x6CC1AA), UpdateProjMatrix_Hook, true);
	}

	// Console widescreen HUD (FixHUD), off: GVR's HUD stretched to the screen with its own 16:9 changes
	if (FixHUD != FIXHUD_OFF)
	{
		// Scale the widescreen HUD scripts' position delta keys for the aspect ratio (FEngHud::SetWideScreenMode)
		HookReferences(hb_FEngHud_SetWideScreenMode, ADDR(0x579DA0), FEngHud_SetWideScreenMode_Hook, FEngHud_SetWideScreenMode_Calls); // Also scales the minimap move
		hb_HudPopup_QueuePackageMessage.fun = injector::MakeCALL(ADDR(0x55E4FE), HudPopup_QueuePackageMessage_Hook, true).get(); // HUD popup sends the widescreen message again
		injector::MakeCALL(ADDR(0x55E54A), HudPopup_QueuePackageMessage_Hook, true);

		// GVR minimap route: follow the minimap group when it moves, and the FE layout (sub_576E80)
		hb_GVRMinimapRoute_Render.fun = injector::MakeCALL(ADDR(0x558BAA), GVRMinimapRoute_Render_Hook, true).get();
		hb_GVRMinimapRoute_SetRect.fun = injector::MakeCALL(ADDR(0x5772FB), GVRMinimapRoute_SetRect_Hook, true).get();
		hb_GVRMinimapRoute_SetMatrix.fun = injector::MakeCALL(ADDR(0x5773FE), GVRMinimapRoute_SetMatrix_Hook, true).get();

		// Turn off GVR's 16:9 HUD (cFEngRender::RenderObject): it made some HUD groups and result screens 75% wide and moved them once, for a stretched 16:9 screen.
		// Take its 800x600 cabinet path instead (GVRIsLowResCabinet), which only reads the minimap position, the widescreen option does the rest like consoles.
		injector::WriteMemory<DWORD>(ADDR(0x5585A5), 0x909001B0, true); // call GVRIsLowResCabinet -> mov al, 1
		injector::WriteMemory<BYTE>(ADDR(0x5585A5) + 4, 0x90, true);
		injector::WriteMemory<DWORD>(ADDR(0x558AE6), 0x909001B0, true); // DNF_ART
		injector::WriteMemory<BYTE>(ADDR(0x558AE6) + 4, 0x90, true);
		injector::WriteMemory<DWORD>(ADDR(0x558B5F), 0x909001B0, true); // GVR_RACERESULTSBACK
		injector::WriteMemory<BYTE>(ADDR(0x558B5F) + 4, 0x90, true);

		// Keep the on-screen raindrops 4:3 like the HUD (eDoRainDrop), they're stretched to the screen like it
		injector::MakeCALL(ADDR(0x6D284F), RainDrop_SetVector_Hook, true); // call [ecx+88h], 6 bytes
		injector::MakeNOP(ADDR(0x6D284F) + 5, 1, true);
		injector::MakeCALL(ADDR(0x6D2922), RainDrop_DrawPrimitiveUP_Hook, true); // call [ecx+14Ch], 6 bytes
		injector::MakeNOP(ADDR(0x6D2922) + 5, 1, true);
	}

	// HUD shake like PC: FEngHud::UpdateShake, cut by GVR (after the SetWideScreenMode and Minimap::Update hooks above, so they're chained)
	if (HUDShake)
	{
		hb_HUDShake_SetWideScreenMode.fun = injector::MakeCALL(HUDSHAKE_SETWIDESCREENMODE_CALL, HUDShake_SetWideScreenMode_Hook, true).get();
		hb_HUDShake_MinimapUpdate.fun = injector::MakeCALL(HUDSHAKE_MINIMAP_UPDATE_CALL, HUDShake_MinimapUpdate_Hook, true).get();
	}

	// --- Performance ---

#ifndef CARBONRELEASE_JUNE // The June exe doesn't read it
	// Read motionUI.txt once instead of for every FE object drawn, the world map was very slow (cFEngRender::RenderObject)
	if (FrontEndStutterFix)
	{
		float MotionUIX, MotionUIY;
		ReadMotionUISettings(&MotionUIX, &MotionUIY);
		injector::WriteMemory<float>(ADDR(0x558500) + 4, MotionUIX, true);
		injector::WriteMemory<float>(ADDR(0x558508) + 4, MotionUIY, true);
		injector::WriteMemory<WORD>(ADDR(0x558510), 0xC031, true); // call ds:fopen -> xor eax, eax (no file)
		injector::MakeNOP(ADDR(0x558512), 4, true);
	}
#endif

	// --- Shutdown ---

#ifndef CARBONRELEASE_JUNE // The June exe leaves with _exit in CloseEverything, before the front end shutdown, and never reboots the PC
	if (ExitCrashFix)
	{
		// Fix crash when quitting with a profile loaded: main menu state manager writes to the already freed user profile (CloseEverything)
		hb_FEShutdown.fun = injector::MakeCALL(ADDR(0x657649), FEShutdown_Hook, true).get(); // CloseEverything
		hb_MainMenuStateManager_SetTimeInMenu.fun = injector::MakeCALL(ADDR(0x5A469F), MainMenuStateManager_SetTimeInMenu_Hook, true).get(); // Main menu state manager destructor
		hb_MainMenuStateManager_IsOnline.fun = injector::MakeCALL(ADDR(0x5A46A4), MainMenuStateManager_IsOnline_Hook, true).get(); // Main menu state manager destructor

		// Fix crash at exit: static destructors free world models and lists whose slot pools CloseEverything already deleted. Exit after CloseEverything like GVR's dongle error bail out (main)
		hb_CloseEverything.fun = injector::MakeCALL(ADDR(0x657A9D), CloseEverything_Hook, true).get();
	}

	// Never reboot the PC on slow shutdown or D3D device failure (system("c:\\shell\\Bin\\shutdown.exe -r ..."))
	if (NeverReboot)
	{
		injector::MakeNOP(ADDR(0x6577F1), 6, true); // CloseEverything
		injector::MakeNOP(ADDR(0x6C6104), 6, true); // D3D device creation
	}
#endif

	return 0;
}
