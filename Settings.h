#pragma once

#include "InGameFunctions.h"

// Settings (NFSCaJailbreakSettings.ini)

// [Main] Enabled
enum EnabledModes
{
	ENABLED_OFF, // Nothing is changed
	ENABLED_ON, // Everything, but only the video settings and the crash fixes with -race or -career
	ENABLED_FORCE // Everything, even with -race or -career
};

// [Display] FOVScaling
enum FOVScalings
{
	FOVSCALING_ORIGINAL, // The game's: the vertical FOV is the horizontal angle scaled, a bit stretched horizontally
	FOVSCALING_PIXEL_PERFECT // The horizontal FOV from the vertical one and the aspect ratio
};

// [HUD] NOSHint
enum NOSHintModes
{
	NOSHINT_OFF, // Never shown
	NOSHINT_HASNOS, // Only when the car has NOS
	NOSHINT_ALWAYS // GVR: for every car
};

// [HUD] BossIcon
enum BossIconModes
{
	BOSSICON_GVR = -1, // Not an ini value (-race): GVR's own, its BOSS icon over GVR's bosses only
	BOSSICON_OFF, // No BOSS icon
	BOSSICON_ARCADECAREER, // Over the bosses in Arcade Career races only
	BOSSICON_ALL // Over every boss in every race, the game's career bosses too
};

// [HUD] FixHUD
enum FixHUDModes
{
	FIXHUD_OFF, // GVR's HUD: stretched to the screen, its own 16:9 changes
	FIXHUD_ON, // The FE, the HUD and the raindrops on the screen kept 4:3, the widescreen option moves the HUD to the sides like consoles
	FIXHUD_FORCE // FIXHUD_ON with the widescreen option always on, and hidden from the video options
};

// [Display] LoadingScreens
enum LoadingScreensModes
{
	LOADINGSCREENS_GVR, // GVR's screens (GVRLoading*.fng and the boot picture)
	LOADINGSCREENS_PC_EXCEPT_ARCADE, // PC's, GVR's for Arcade Career races and with -race/-career
	LOADINGSCREENS_PC // PC's everywhere: Loading_Tips.fng with a tip, Loading.fng without one
};

// [Display] GVRLoadingScreenPick
enum GVRLoadingScreenPicks
{
	GVRLOADINGSCREENPICK_ONCE, // Once a launch like GVR, only its texture loaded
	GVRLOADINGSCREENPICK_EVERY_LOAD // For every load (career win/time/score/boss screens per race), every texture of UNIQUEBOOTTEXTURES loaded
};

// [Misc] Cursor
enum CursorModes
{
	CURSOR_INGAME,
	CURSOR_OS,
	CURSOR_BOTH
};

// --- Window mode (DAL 5101, new) ---
#define DAL_WINDOW_MODE 5101 // Unused by DALOptions
#define DAL_LANGUAGE 5102 // Unused by DALOptions too, [InterfaceOptions] Language
// --- Composed music option ([Audio] PCRaceMusic = 2): PC's music for each race type on or off, saved like the video settings ---
#define DAL_COMPOSED_MUSIC 5103
enum WindowModes // Same values as [Display] WindowMode in the ini
{
	WINDOWMODE_FULLSCREEN,
	WINDOWMODE_BORDERLESS,
	WINDOWMODE_BORDER,
	WINDOWMODE_RESIZABLE,
	WINDOWMODE_BORDERLESS_FULLSCREEN, // Back buffer aspect ratio kept, black bars around it
	WINDOWMODE_BORDERLESS_FULLSCREEN_STRETCHED,
	WINDOWMODE_COUNT
};

extern std::filesystem::path JailbreakSettingsPath;
extern bool UseConsoleBootSequence; // PS3's boot: loading_boot.fng while GLOBALB loads, PS3's boot flow states
extern bool UseConsoleFEngObjects; // FNG objects for consoles instead of the PC ones
extern bool HasRaceArgument; // -race on the command line: GVR's arcade race flow

// [Main]
extern int Enabled;

// [Boot]
extern bool SkipDongleCheck;
extern bool BootToFrontEnd;
extern bool LanguageSelect;
extern bool LoadAnyLanguage;
extern bool LanguageFormats;
extern bool FallbackToEnglishSubs;

// [FontReplacements]
extern std::vector<std::pair<unsigned int, unsigned int>> FontReplacements; // FEHashUpper of the missing font, of the one drawn instead
enum FallbackToEnglishMoviesMode
{
	FALLBACKMOVIES_OFF,
	FALLBACKMOVIES_NTSC, // A movie missing in the language plays the English NTSC one, then the PAL one
	FALLBACKMOVIES_PAL, // ... the English PAL one, then the NTSC one
};
extern int FallbackToEnglishMovies;
extern bool PCSplashScreen;
extern bool SplashScreenStartPrompt;
extern bool SplashScreenHDBlurb;

// [Race]
extern bool ReturnToFrontEnd;
extern bool PCRaceLogic;
extern bool PCAISkill;
extern bool PCRaceProgress;
extern bool PCTriggers;
extern bool TriggerAvailability;
// extern bool TollboothIconFix;
enum PCCameraMode
{
	PCCAMERA_OFF, // GVR's
	PCCAMERA_EXCEPT_ARCADECAREER, // Like PC, GVR's in Arcade Career races
	PCCAMERA_ALWAYS, // Like PC everywhere
};
extern int PCChaseCamera; // PCCameraMode: the chase cameras follow the car with lag
extern int HoodCamera; // PCCameraMode: the hood camera can be chosen
extern bool NoAutoReset;
extern bool NoCatchUp; // No catch up in any race: GRaceParameters::GetCatchUp says no to the AI skill, GRaceStatus::ComputeCatchUpSkill does nothing
extern bool SpawnWingmen;
extern bool RacerGoals;
extern bool FinishCamera;
extern bool PCIntroNIS;
extern bool PCPostRaceResults;
extern bool ReleaseBrakesAfterRace;
extern bool PCDriftPhysics;
extern bool DriftTooSlow; // Drift events end when you fall too far behind a 7 m/s pace, with two warnings first, like PC
extern bool CanyonDriftMultiplier; // Canyon drift's clean section multiplier (up to x20) like PC
extern bool DriftOpponents; // AI drift scores in drift events (GVR's DriftScoring ctor turns them off)
extern bool StopCarOnReset;
extern bool AutoReverse;
extern bool SpeedBreaker;

// [GvrTuning]
enum CarOverrideMode // DisableCarOverrideIni
{
	CAROVERRIDE_ON, // GVR's caroverride*.ini as it is
	CAROVERRIDE_DISABLED, // Not loaded: the cars' own handling
	CAROVERRIDE_NO_CAR, // Loaded without car_override (the DB9 the car's attributes come from), its other values still apply
	CAROVERRIDE_ONLY_CAR, // Only car_override: the DB9's attributes, none of the other values
};
extern int DisableCarOverrideIni; // CarOverrideMode
extern bool DisableAIPresetIni;
extern bool DisableAIActionIni;
extern bool DisableSteeringIni;

// [CustomCars]
extern bool DisableBodyLookupIni;
extern bool DisablePaintLookupIni;
extern bool DisableTireLookupIni;
extern bool DisableVinylLookupIni;

// [ArcadeCareer]
extern bool ArcadeCareerEnabled;
extern bool ACYear2Unlocked; // ArcadeCareer = 2: Year 2 is open from the start
extern bool ACGVRCareerRules;
extern bool ACGVRRaceLogic;
#define ACDIFFICULTY_RANDOM 3
#define ACCATCHUP_RANDOM 2
extern int ACDifficulty; // Arcade Career races' AI difficulty (GRace::Difficulty), -1 = the race's own, 3 = random
extern int ACCatchUp; // Arcade Career races' catch up: 0/1, -1 = the race's own, 2 = random
extern bool ACDriftGoalScores; // Arcade Career drift events: the leading AI drifter's score is the points goal
extern bool ACAutosave; // Arcade Career: autosave when an event's progress changes, back on the event list
extern bool ACDisableAIPresetIni;
extern int ACDisableCarOverrideIni; // CarOverrideMode
extern bool ACEventLaps;
enum ACEventMode { ACEVENT_OFF, ACEVENT_ON, ACEVENT_RANDOM };
#define ACEVENT_MAX_OPPONENTS 19
extern int ACEventTraffic; // ACEventMode: the race's own, the event's, random
extern int ACEventOpponents; // 0 = the race's own, 1 = the event's, 2+ = that many, negative = random from 1 up to that many (max ACEVENT_MAX_OPPONENTS)
extern bool ACEventCars;
extern int ACCarSelection; // Arcade Career car: 0 = random (EventCars), 1 = car select with the event area's list, 2 = car select with every category
extern bool ACArcadePresets;
extern bool ACArcadePresetsUnlockAll; // Debug: every Arcade Presets car, unlocked or not
extern bool TimeOfDayLighting; // [Display]: the time of day moves the world, car, reflection and fog brightness (night 0, the game's look 0.45, morning 1)
extern bool RandomTimeOfDay; // [TimeOfDay] RandomTime: a random time for free roam and races without their own time
extern bool StopTimeOfDayWhenPaused; // [TimeOfDay] StopWhenPaused: the time of day's clock stops while the game is paused
extern bool TimeOfDayPreview; // [TimeOfDay] Preview: no pause blur or dark background while the Time of Day slider is highlighted in game
extern bool ShowEventID; // Debug: the event ID in the world map's top right corner
enum eDebugCameras { DEBUGCAMERAS_OFF, DEBUGCAMERAS_ON, DEBUGCAMERAS_WATCHCARHUD }; // WATCHCARHUD: the HUD shows the watch car camera's car too
extern int DebugCameras;
extern float CameraShake; // Strength, 0 = off
extern bool KeepVolumeOptions;
extern bool WheelForceFeedback;
extern bool PCInputPausing;
extern int RoofBeacon; // -beacons
extern int OnlineRewardCards; // eOnlineRewardCards
extern std::string OnlineRewardCardsCode;
extern std::string ACCarLists[4]; // [ArcadeCareerCars] Muscle, Import, Exotic, Extreme: comma separated preset cars, empty = built-in list

// [Audio]
extern bool EnableSound;
extern int AudioPoolSize;
enum PCRaceMusicMode
{
	PCRACEMUSIC_OFF, // GVR: licensed songs in every race
	PCRACEMUSIC_ON, // PC's music for each race type
	PCRACEMUSIC_OPTION, // ... with a Composed Music option in the audio options (DAL_COMPOSED_MUSIC)
	PCRACEMUSIC_COUNT
};
extern int PCRaceMusic;
extern bool ExtraResources;
extern bool OptionalResources;
extern bool ExtraLanguageFile;
extern bool RestoreSpeech;

// [Input]
extern bool PCKeyboardDefaults;
extern bool PCJoystickDefaults;
extern bool AssignControls;
extern bool SaveControlsToIni;

// [HUD]
#define PLAYERNAME_MAX_LENGTH 15
extern int FixHUD;
extern float HudAspectRatioConstraint; // 0 = Auto
extern bool PlayerName; // Replace GVR's cabinet name
extern std::string CustomPlayerName; // Empty = the profile name
extern bool HideGVRTimer;
extern bool HUDShake; // [HUD]: the HUD shakes with the camera, like PC
extern bool PCHUDTimeLeft; // Arcade Career races on the PC HUD: GVR's time left instead of the time elapsed
extern int PCHUDTimerFormat; // PCHUDTimerFormatMode (Timer.h)
extern bool PCHUDTimeColor; // The PC HUD's race time keeps its own color instead of GVR's white
extern bool LocalizedSpeedUnits; // The speedometer's KM/H from the language file
extern bool PCHUDHurryTimer; // Arcade Career races on the PC HUD: the HURRY flasher in GVR's last 10 seconds
extern bool PCHUDTimeBonus; // Arcade Career races on the PC HUD: TIME BONUS / NEXT CHECKPOINT flashers at GVR's checkpoint time awards
extern bool GVRGearDisplay;
extern bool GVRManualTachometer; // GVR's HUD: the manual tachometer (gear, RPM meter, redline) with automatic too, like PC
extern bool ScoutTrail; // A scout wingman's shortcut trail on the minimap (PC Minimap::UpdatePathFinderElements)
extern bool MinimapIcons; // Event, shop and speedtrap icons on the minimap
extern bool MinimapFinishLine; // PC's finish line icon
extern bool MinimapFinishLineLapColor; // Green until the last lap like GVR's banner icons
extern bool PursuitBreakerIcons; // On the minimap and world map
extern float AutosaveIconDuration; // Seconds the save icon stays up at least, 0 = like the game
extern bool MinimapRacerColor; // Orange opponents like PC
extern bool PCFNGsEnabled; // PCFNGsMode isn't PCFNGS_OFF
// [HUD] PCFNGs
enum PCFNGsModes
{
	PCFNGS_OFF, // GVR's packages
	PCFNGS_EXCEPT_ARCADECAREER_HUD, // PC packages, GVR's HUD in Arcade Career races
	PCFNGS_ALWAYS, // PC packages everywhere
};
extern int PCFNGsMode;
enum WingmanIconsMode
{
	WINGMANICONS_GVR,
	WINGMANICONS_PC,
	WINGMANICONS_HIDE_AFTER_RACE, // PC's, gone once the player's race is over
	WINGMANICONS_COUNT,
};
extern int WingmanIcons;
extern int BossIcon; // BossIconModes
extern int CrewMeterAndSplitTimes;
// [HUD] CrewMeterAndSplitTimes
enum CrewMeterModes
{
	CREWMETER_OFF,
	CREWMETER_ON, // The crew meter and split times
	CREWMETER_LIVE_NEXT_CHECKPOINT // Also counts down the NEXT CHECKPOINT flasher's time (vanilla shows the time left when it appeared)
};
extern bool HideMotionPrompt;
extern int NOSHint;
extern bool HideProgressFlyIn;

// [Profile]
#define SAVEFOLDER_DEFAULT "NFS Carbon Arcade"
extern bool EnableMemcard;
extern bool ProfileFixes; // [Profile]: no 10 profile limit, deleting from the load list, loading edited profiles
extern std::string SaveFolder; // Folder in Documents (PC: NFS Carbon)
extern bool DefaultCarStable;

// [Display]
extern bool BetterVideoOptions;
extern int DisplayResX; // Negative = from the registry or Settings.ini
extern int DisplayResY;
extern int DisplayWindowMode;
extern bool WindowPositionSet;
extern int WindowPositionX; // Outer window position
extern int WindowPositionY;
extern bool FixFOV;
extern int FOVScaling;
enum HeadlightViewsMode
{
	HEADLIGHTVIEWS_OFF, // GVR: no headlight beams on the road
	HEADLIGHTVIEWS_PLAYER, // The player's car only (the AI racer's view flickers)
	HEADLIGHTVIEWS_ONE_AI, // The player's car and one AI racer
	HEADLIGHTVIEWS_PC, // The player's car and up to two AI racers, like PC (two only when the player's car has no view: there are two headlight views)
	HEADLIGHTVIEWS_COUNT,
};
extern int HeadlightViews; // [Display]
enum DepthOfFieldMode
{
	DEPTHOFFIELD_GVR, // The whole picture is blurred while it's on
	DEPTHOFFIELD_ON, // Like PS3, with DepthOfFieldFalloffScale
	DEPTHOFFIELD_OFF,
	DEPTHOFFIELD_COUNT,
};
extern int DepthOfField; // Blurs what's out of the camera's focus (scenes and the front end)
extern float DepthOfFieldFalloffScale; // [Display]: how fast the blur grows out of focus (GVR's 1.0, PS3's DOF_FALLOFF_SCALE 0.45)
enum PauseBlurMode
{
	PAUSEBLUR_OFF, // GVR
	PAUSEBLUR_ON,
	PAUSEBLUR_COUNT,
};
extern int PauseBlur; // Blurs the scene behind the pause menu
extern float PauseBlurStrength; // Multiplies the pause blur
enum FullScreenBackgroundsMode
{
	FULLSCREENBACKGROUNDS_OFF, // GVR: only the 4:3 FE area and a bit more
	FULLSCREENBACKGROUNDS_STRETCH, // Cover the whole screen
	FULLSCREENBACKGROUNDS_TRANSPARENT, // Not drawn (completely transparent)
	FULLSCREENBACKGROUNDS_COUNT,
};
extern int FullScreenBackgrounds; // [Display]: dark FE backgrounds and fades that cover the FE area's width or height
extern bool HDFontSupport; // Aero_'s HD Content Support ([HDContentSupport])
extern bool HDCursorSupport;
enum LightFlaresMode // [Display] LightFlares
{
	LIGHTFLARES_GVR, // Drawn with a scenery effect
	LIGHTFLARES_PC, // Drawn with the flare shader, and road reflections that don't shrink at higher resolutions
	LIGHTFLARES_PS3, // And PS3's narrower, longer road reflections
	LIGHTFLARES_COUNT,
};
extern int LightFlares;
extern bool HDReflections; // Aero_'s HD Reflections ([HDReflections])
enum HDRDetailsMode
{
	HDR_DETAILS_OFF,
	HDR_DETAILS_ROAD,
	HDR_DETAILS_MIRROR_PARTICLES,
};
enum HDRContrastMode
{
	HDR_CONTRAST_OFF,
	HDR_CONTRAST_XBOX360,
	HDR_CONTRAST_PS3,
};
enum HDRFlareSizeMode
{
	HDR_FLARESIZE_OFF,
	HDR_FLARESIZE_CUBEMAP,
	HDR_FLARESIZE_MIRROR,
};
struct HDReflectionsSettings
{
	bool AutoRes = false;
	float CubemapScale = 1.0f;
	float PIPScale = 1.0f;
	float MirrorScale = 1.0f;
	float RoadScale = 1.0f;
	bool OldGPUCompatibility = false;
	int FECubemapRes = 256;
	int CubemapRes = 256;
	int PIPRes = 256;
	int MirrorResX = 0; // 0 = the game's own size, from the screen's
	int MirrorResY = 0;
	int RoadResX = 0;
	int RoadResY = 0;
	bool ImproveReflectionLOD = false;
	int RestoreDetails = HDR_DETAILS_OFF;
	int ReflectionContrast = HDR_CONTRAST_OFF;
	bool AlignmentFix = false;
	bool AspectRatioFix = false;
	bool FECubemapFix = false;
	int ForceEnvironmentMap = 0;
	int TrueFlareSize = HDR_FLARESIZE_OFF;
	float CopFlareScale = 0.0f;
	bool RestoreSkybox = false;
	bool EnableMirror = false;
	bool RealFrontEndReflections = false;
	float ReflectionBlurStrength = 1.0f;
	float VehicleReflectionBrightness = 1.0f;
	int ReplaceVisualTreatmentIG = 0;
	int ReplaceVisualTreatmentFE = 0;
	bool TrafficSignFix = false;
	bool DisableFlareRotation = false;
	bool RealisticChrome = false;
};
extern HDReflectionsSettings HDR; // Only used with HDReflections
struct TimeOfDaySettings // [TimeOfDay]: the values of [Display] TimeOfDayLighting and RandomTimeOfDay
{
	float GameLook = 0.45f; // The time with the game's own look (brightness and fog 1), the time the game starts with (TIME_OF_DAY_DEFAULT)
	float LightMin = 0.55f; // World, car and reflection brightness at 0
	float LightMax = 1.5f; // ... at 1
	float FogMin = 0.6f; // Fog brightness at 0
	float FogMax = 1.35f; // ... at 1
	float FogGreyMin = 0.0f; // How much the fog goes grey at 0 (0 - 1)
	float FogGreyMax = 0.35f; // ... at 1
	float RandomMin = 0.05f; // RandomTimeOfDay's range (eTimeOfDayLighting::UpdateTime's in the world)
	float RandomMax = 0.95f;
	float FEMin = 0.35f; // The clock's range in the front end (eTimeOfDayLighting::UpdateTime turns back at its ends)
	float FEMax = 0.65f;
	float WorldMin = 0.05f; // ... in races and free roam
	float WorldMax = 0.95f;
	float OptionMin = 0.0f; // The Time of Day option's range (the game's FeOptionsScreen::AddDalOption: 0 - 1)
	float OptionMax = 1.0f;
	float OptionStep = 0.01f; // ... and step (the game's 0.1)
};
extern TimeOfDaySettings TimeOfDayValues;
enum MotionBlurMode
{
	MOTIONBLUR_GVR, // Only with NOS, the option is ignored
	MOTIONBLUR_PC, // The Motion Blur option decides
	MOTIONBLUR_COUNT,
};
extern int MotionBlur;
extern float MotionBlurStrength; // Multiplies the motion blur's length (1.0 = PC's and GVR's)
enum CarCameraZoomLimitMode
{
	CARCAMERAZOOMLIMIT_GVR,
	CARCAMERAZOOMLIMIT_PC,
	CARCAMERAZOOMLIMIT_PC_LARGE_TRAFFIC_GVR, // PC's, GVR's for vans, trucks and other large traffic vehicles
	CARCAMERAZOOMLIMIT_COUNT,
};
extern int PCCarCameraZoomLimit; // Garage and photo mode camera
extern bool PhotoModeControls; // Photo mode in races and free roam: rotation keys, zoom stops on release
extern bool RearViewMirrorAndPIP;
extern bool GVRHUDNoMirrorAndPIP;
extern int LoadingScreens; // LoadingScreensModes
extern bool NISLoadingScreen; // Loading screen while a scene loads
extern int GVRLoadingScreenPick; // GVRLoadingScreenPicks
extern bool KeepUniqueBootTexturesLoaded; // UNIQUEBOOTTEXTURES.BIN loaded as a global file, not unloaded with the front end

// [VideoOptions] (with BetterVideoOptions, in menu order)
extern bool VideoOptionBrightness; // Also sets the brightness from the option, the game keeps GVR's fixed brightness without it
extern bool VideoOptionScreenScale;
extern bool VideoOptionScreenPositionX;
extern bool VideoOptionScreenPositionY;
extern bool VideoOptionTimeOfDay;
extern bool VideoOptionWidescreen;

// [InterfaceOptions]
extern bool InterfaceOptionLanguage;

// [Fixes]
extern bool RoadReflectionFix; // Road reflections fill their whole texture
extern bool AltTabFix;
extern bool MovieCrashFix;
extern bool MovieStallFix;
extern bool GVRStartLineFix;
extern bool PCAudioMode;
extern bool PauseMenuAudioMode;
extern bool SkippableMovies;
extern bool AudioOptionsCrashFix;
extern bool FreeRoamLoadingFix;
extern bool ProfileLoadCrashFix;
extern bool ExitCrashFix;
extern bool NeverReboot;
extern bool FrontEndStutterFix;
extern bool CrashHandler;
extern bool CarSelectFilters;
extern bool CarSelectDebugCategory;
extern bool CarSelectCrewCategory;
extern bool CarSelectCarLotCategory;
extern bool CarLoaderHangFix;
extern bool GVRPlayerCarClass; // GVR's player car class from the car type without a -car argument (caroverride ini)
extern bool GVRCheckpointDataReload; // GvrCheckpointData.hoo read for every race, not only the first one
extern bool GVRRaceProgressReset; // GVR's checkpoint/lap counters, timer expiry and finish flags cleared for every race
extern bool SpeechCacheShutdownFix;
extern bool EATraxOffFix; // Races play no licensed songs with the EA Trax option off, like PC (GVR's switch between licensed songs and ambience every frame)
extern bool CarUnloadCrashFix; // CarLoader::Unload leaves a car that's still loading alone like PC (crash leaving the front end after setting a crew member active)
extern bool CrewVehicleLoadedFix; // Game.IsCrewVehicleLoaded works in career like PC (endless loading screen after a defector car)
extern bool NotifyRaceFinishedCrashFix; // Game.NotifyRaceFinished(nil) from race scripts uses the first player's car like PC (canyon duel win crash)
extern bool PositionalAudioNaNFix; // A NaN car position no longer crashes the positional audio (0x45491C)
enum TrackStreamerUnloadMode
{
	TRACKSTREAMERUNLOAD_OFF, // GVR's: keep every section
	TRACKSTREAMERUNLOAD_ON, // Arcade Career races keep them while there's room
	TRACKSTREAMERUNLOAD_ALWAYS, // Arcade Career races too
};
extern int TrackStreamerUnloadFix; // Map sections left behind are unloaded, free roam no longer runs out of memory
extern bool IslandGridFix; // The collision grid follows the island (city or canyon) the player is on
extern bool PCPerfectLaunch; // PVehicle::Launch starts the perfect launch at GO like PC
extern bool NoCurveBraking; // AIActionRaceBase::GetPotentialSpeedForSkill ignores the path curvature (PC has the limit)
extern bool NoResetAtGo; // Game_SetAllStaging doesn't put the cars on the ground at GO, like PC
extern bool CollisionSweepNaNFix; // A NaN body position no longer crashes the collision pair search (0x6BEE50)
extern bool FinalizeRaceStats; // The racers still driving when the race ends get their results like PC
extern bool AdaptiveDifficulty; // Career rivals get harder when you win and easier when you lose like PC
extern bool StopMasterTimer; // The race clock stops when the race ends like PC
extern bool CrewMemberWinFix; // Career races won by the player's crew members count as wins
extern bool CrewRaceFix; // GRaceStatus::IsCrewRace answers like PC: crew wins on the results screen, crew perks

// [ScreenPrintf]
extern bool DoScreenPrintf; // Enabled
extern bool ScreenPrintfFrameRate;
extern bool ScreenPrintfPosition;
extern bool ScreenPrintfMemory;
extern bool ScreenPrintfFEPackage;
extern bool ScreenPrintfLoadingTime;
extern bool ScreenPrintfMovies;
extern bool ScreenPrintfMovieTime;
extern bool ScreenPrintfNIS;
extern bool ScreenPrintfPursuit;
extern bool ScreenPrintfFESounds;
extern bool ScreenPrintfVehicleSurface;
extern bool ScreenPrintfDebugCamera;

// [Misc]
extern bool WriteSettingsToFile;
extern std::string CustomUserFilesDirectoryInGameDir; // Folder name, empty = off (Documents)
extern int ScreenshotLocation; // ScreenshotLocations
extern int ScreenshotFormat; // ScreenshotFormats
extern int ScreenshotDelay; // ms

// [Misc] ScreenshotLocation
enum ScreenshotLocations
{
	SCREENSHOTLOCATION_GAME, // The game folder, the game's
	SCREENSHOTLOCATION_GAME_SCREENSHOTS, // <Game folder>\Screenshots
	SCREENSHOTLOCATION_USERFILES, // <User files folder (Documents\<SaveFolder>)>\Screenshots
	SCREENSHOTLOCATION_PICTURES, // Pictures
	SCREENSHOTLOCATION_PICTURES_SAVEFOLDER // Pictures\<SaveFolder>
};

// [Misc] ScreenshotFormat (Screenshot.cpp ScreenshotFormats)
#define SCREENSHOTFORMAT_JPG 0
#define NUM_SCREENSHOTFORMATS 9
#define SCREENSHOTDELAY_DEFAULT 500 // ms
extern int CursorMode;
extern bool DisableTakeover;
extern bool UnlockAllThings;
extern bool UnlockAllCars; // [Misc]: GVR's "every car is unlocked" answer (DAL 7003) without the rest of UnlockAllThings
extern bool ForceCollectorsEdition; // Without it, Collector's Edition needs GLOBAL\InGameC.bun
extern bool DebugCarCustomize;

// [Debug]
extern bool DebugLogEnabled;
extern bool AudioTrace;

bool IsCommandLineArgumentPresent(const char* Name);
void ReadSettings();
