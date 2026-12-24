#include "stdafx.h"
#include "Timer.h"
#include "Settings.h"
#include "InGameFunctions.h"
#include <algorithm>
#include "Helpers.h"
#include "WidescreenHUD.h"
#include "VideoSettings.h"
#include "DepthOfField.h"

std::filesystem::path JailbreakSettingsPath;
bool HasRaceArgument;

// [Main]
int Enabled = ENABLED_ON;

// [Boot]
bool SkipDongleCheck = true;
bool BootToFrontEnd = true;
bool LanguageSelect = false;
bool InterfaceOptionLanguage = true;
bool LoadAnyLanguage = true;
bool LanguageFormats = true;
std::vector<std::pair<unsigned int, unsigned int>> FontReplacements;
bool FallbackToEnglishSubs = false;
int FallbackToEnglishMovies = FALLBACKMOVIES_NTSC;
bool PCSplashScreen = true;
bool SplashScreenStartPrompt = false;
bool SplashScreenHDBlurb = true;
bool UseConsoleBootSequence = false;
bool UseConsoleFEngObjects = false;

// [Race]
bool ReturnToFrontEnd = true;
bool PCRaceLogic = true;
bool PCAISkill = true;
bool PCRaceProgress = true;
bool PCTriggers = true;
bool TriggerAvailability = true;
// bool TollboothIconFix = false;
int PCChaseCamera = PCCAMERA_EXCEPT_ARCADECAREER;
int HoodCamera = PCCAMERA_EXCEPT_ARCADECAREER;
bool NoAutoReset = true;
bool NoCatchUp = false;
bool SpawnWingmen = true;
bool RacerGoals = true;
bool FinishCamera = true;
bool PCIntroNIS = true;
bool PCPostRaceResults = true;
bool ReleaseBrakesAfterRace = true;
bool PCDriftPhysics = true;
bool DriftOpponents = true;
bool CanyonDriftMultiplier = true;
bool DriftTooSlow = true;
bool StopCarOnReset = true;
bool AutoReverse = true;
bool SpeedBreaker = true;

// [GvrTuning]
int DisableCarOverrideIni = CAROVERRIDE_DISABLED;
bool DisableAIPresetIni = true;
bool DisableAIActionIni = false;
bool DisableSteeringIni = false;

// [CustomCars]
bool DisableBodyLookupIni = false;
bool DisablePaintLookupIni = false;
bool DisableTireLookupIni = false;
bool DisableVinylLookupIni = false;

// [ArcadeCareer]
bool ArcadeCareerEnabled = false;
bool ACYear2Unlocked = false;
bool ACGVRCareerRules = true;
bool ACGVRRaceLogic = true;
bool ACDisableAIPresetIni = false;
int ACDisableCarOverrideIni = CAROVERRIDE_DISABLED;
bool ACEventLaps = true;
int ACEventTraffic = ACEVENT_ON;
int ACEventOpponents = ACEVENT_ON;
bool ACEventCars = true;
int ACCarSelection = 0;
bool ACDriftGoalScores = true;
int ACDifficulty = 1;
int ACCatchUp = 1;
bool ACAutosave = true;
bool ACArcadePresets = true;
bool ACArcadePresetsUnlockAll = false;
bool ShowEventID = false;
bool TimeOfDayLighting = true;
bool RandomTimeOfDay = true;
bool StopTimeOfDayWhenPaused = true;
bool TimeOfDayPreview = true;
int DebugCameras = DEBUGCAMERAS_OFF;
float CameraShake = 1.0f;
bool KeepVolumeOptions = true;
bool WheelForceFeedback = true;
bool PCInputPausing = true;
int RoofBeacon = 0;
int OnlineRewardCards = 1;
std::string OnlineRewardCardsCode = "notimpossible";
std::string ACCarLists[4];

// [Audio]
bool EnableSound = true;
bool RestoreSpeech = true;
int AudioPoolSize = 64;
int PCRaceMusic = PCRACEMUSIC_OPTION;
bool ExtraResources = true;
bool OptionalResources = true;
bool ExtraLanguageFile = true;

// [Input]
bool PCKeyboardDefaults = true;
bool PCJoystickDefaults = true;
bool AssignControls = true;
bool SaveControlsToIni = true;

// [HUD]
int FixHUD = FIXHUD_ON;
float HudAspectRatioConstraint; // 0 = Auto
bool PlayerName = true;
std::string CustomPlayerName;
bool HideGVRTimer = true;
bool HUDShake = true;
bool PCHUDTimeLeft = true;
int PCHUDTimerFormat = PCHUDTIMER_PC;
bool PCHUDTimeColor = true;
bool LocalizedSpeedUnits = true;
bool PCHUDTimeBonus = true;
bool PCHUDHurryTimer = true;
bool GVRGearDisplay = true;
bool GVRManualTachometer = true;
bool MinimapIcons = true;
bool ScoutTrail = true;
bool MinimapFinishLine = true;
bool MinimapFinishLineLapColor = true;
bool PursuitBreakerIcons = true;
float AutosaveIconDuration = 1.5f;
bool MinimapRacerColor = true;
bool PCFNGsEnabled = true;
int PCFNGsMode = PCFNGS_EXCEPT_ARCADECAREER_HUD;
int WingmanIcons = WINGMANICONS_HIDE_AFTER_RACE;
int CrewMeterAndSplitTimes = CREWMETER_LIVE_NEXT_CHECKPOINT;
bool HideMotionPrompt = true;
int NOSHint = NOSHINT_HASNOS;
int BossIcon = BOSSICON_ARCADECAREER;
bool HideProgressFlyIn = false;

// [Profile]
bool EnableMemcard = true;
std::string SaveFolder = SAVEFOLDER_DEFAULT;
bool DefaultCarStable = true;
bool ProfileFixes = true;

// [Display]
bool BetterVideoOptions = true;
int DisplayResX = -1, DisplayResY = -1, DisplayWindowMode = -1;
bool WindowPositionSet;
int WindowPositionX, WindowPositionY;
bool FixFOV;
int FOVScaling = FOVSCALING_ORIGINAL;
int HeadlightViews = HEADLIGHTVIEWS_PLAYER;
bool RearViewMirrorAndPIP = true;
bool GVRHUDNoMirrorAndPIP = true;
int DepthOfField = DEPTHOFFIELD_ON;
float DepthOfFieldFalloffScale = DEPTHOFFIELD_GVR_FALLOFF_SCALE;
int PauseBlur = PAUSEBLUR_ON;
float PauseBlurStrength = 1.0f;
int FullScreenBackgrounds = FULLSCREENBACKGROUNDS_STRETCH;
bool HDFontSupport = true;
bool HDCursorSupport = true;
int LightFlares = LIGHTFLARES_PC;
bool HDReflections = true;
HDReflectionsSettings HDR;
TimeOfDaySettings TimeOfDayValues;
int MotionBlur = MOTIONBLUR_PC;
float MotionBlurStrength = 1.0f;
int PCCarCameraZoomLimit = CARCAMERAZOOMLIMIT_PC_LARGE_TRAFFIC_GVR;
bool PhotoModeControls = true;
int LoadingScreens = LOADINGSCREENS_PC_EXCEPT_ARCADE;
bool NISLoadingScreen = true;
int GVRLoadingScreenPick = GVRLOADINGSCREENPICK_EVERY_LOAD;
bool KeepUniqueBootTexturesLoaded = false;

// [VideoOptions]
bool VideoOptionBrightness = true;
bool VideoOptionScreenScale = true;
bool VideoOptionScreenPositionX = true;
bool VideoOptionScreenPositionY = true;
bool VideoOptionTimeOfDay = true;
bool VideoOptionWidescreen = true;

// [Fixes]
bool AltTabFix = true;
bool RoadReflectionFix = true;
bool MovieCrashFix = true;
bool MovieStallFix = true;
bool GVRStartLineFix = true;
bool PCAudioMode = true;
bool PauseMenuAudioMode = true;
bool SkippableMovies = true;
bool AudioOptionsCrashFix = true;
bool FreeRoamLoadingFix = true;
bool ProfileLoadCrashFix = true;
bool ExitCrashFix = true;
bool NeverReboot = true;
bool FrontEndStutterFix = true;
bool CrashHandler = true;
bool CarSelectFilters = true;
bool CarSelectDebugCategory = false;
bool CarSelectCrewCategory = false;
bool CarSelectCarLotCategory = false;
bool CarLoaderHangFix = true;
bool GVRCheckpointDataReload = true;
bool GVRRaceProgressReset = true;
bool GVRPlayerCarClass = true;
bool SpeechCacheShutdownFix = true;
bool FinalizeRaceStats = true;
bool AdaptiveDifficulty = true;
bool StopMasterTimer = true;
bool CrewMemberWinFix = true;
bool CrewRaceFix = true;
bool PositionalAudioNaNFix = true;
int TrackStreamerUnloadFix = TRACKSTREAMERUNLOAD_ON;
bool IslandGridFix = true;
bool PCPerfectLaunch = true;
bool NoResetAtGo = true;
bool NoCurveBraking = false;
bool CollisionSweepNaNFix = true;
bool NotifyRaceFinishedCrashFix = true;
bool CrewVehicleLoadedFix = true;
bool CarUnloadCrashFix = true;
bool EATraxOffFix = true;

// [ScreenPrintf] (PS3 flag names)
bool DoScreenPrintf; // Enabled (PS3: DoScreenPrintf)
bool ScreenPrintfFrameRate = true; // PS3: DisplayFrameRate
bool ScreenPrintfPosition = true;
bool ScreenPrintfMemory = true;
bool ScreenPrintfFEPackage = true;
bool ScreenPrintfLoadingTime = true; // PS3: gUseShowLoadingTime
bool ScreenPrintfMovies = true; // PS3: FMVScreenPrintf
bool ScreenPrintfMovieTime = true; // PS3: IsMovieTimerPrintf
bool ScreenPrintfNIS = true; // PS3: bEnableNisTextDisplay
bool ScreenPrintfPursuit = true; // PS3: DebugMenu::PursuitPrintf
bool ScreenPrintfFESounds = false; // PS3: DEBUG_PRINT_FE_SND
bool ScreenPrintfVehicleSurface = true; // ProStreet: PrintVehicleSurface
bool ScreenPrintfDebugCamera = true;

// [Misc]
bool WriteSettingsToFile;
std::string CustomUserFilesDirectoryInGameDir;
int ScreenshotLocation = SCREENSHOTLOCATION_GAME;
int ScreenshotFormat = SCREENSHOTFORMAT_JPG;
int ScreenshotDelay = SCREENSHOTDELAY_DEFAULT;
int CursorMode = CURSOR_INGAME;
bool DisableTakeover;
bool UnlockAllThings = false;
bool UnlockAllCars = false;
bool ForceCollectorsEdition = true;
bool DebugCarCustomize = false;

// [Debug]
bool DebugLogEnabled = true;
bool AudioTrace = true;

// GVR's ArgManager takes "-name" or "/name" (any case), its value is the next argument
bool IsCommandLineArgumentPresent(const char* Name)
{
	const char* CommandLine = GetCommandLineA();
	std::string Argument;
	bool InQuotes = false;

	for (const char* c = CommandLine;; c++)
	{
		if (*c == '"') InQuotes = !InQuotes;
		else if (*c && (InQuotes || (*c != ' ' && *c != '\t'))) Argument += *c;
		else
		{
			if (Argument.size() > 1 && (Argument[0] == '-' || Argument[0] == '/') && !_stricmp(Argument.c_str() + 1, Name)) return true;
			Argument.clear();
			if (!*c) break;
		}
	}
	return false;
}

bool ReadBool(mINI::INIStructure& Settings, const char* Section, const char* Key, bool DefaultValue)
{
	return mINI_ReadInteger(Settings, Section, Key, DefaultValue) != 0;
}

// Text value without the spaces and quotes around it
std::string ReadString(mINI::INIStructure& Settings, const char* Section, const char* Key, const char* DefaultValue)
{
	if (!Settings.has(Section) || !Settings[Section].has(Key)) return DefaultValue;

	std::string Value = Settings[Section][Key];
	Value = Value.substr(0, Value.find("//")); // mINI misses the comment when the value has a slash of its own
	size_t Start = Value.find_first_not_of(" \t");
	size_t End = Value.find_last_not_of(" \t");
	Value = Start == std::string::npos ? "" : Value.substr(Start, End - Start + 1);
	if (Value.size() >= 2 && Value.front() == '"' && Value.back() == '"') Value = Value.substr(1, Value.size() - 2);
	return Value;
}

void ReadSettings()
{
	auto WorkingDirectory = std::filesystem::current_path();
	auto SettingsPath = WorkingDirectory / "scripts" / "NFSCaJailbreakSettings.ini";
	if (!std::filesystem::exists(SettingsPath)) SettingsPath = WorkingDirectory / "NFSCaJailbreakSettings.ini";
	JailbreakSettingsPath = SettingsPath;

	mINI::INIFile SettingsFile(SettingsPath.string());
	mINI::INIStructure Settings;
	SettingsFile.read(Settings);

	// Main
	Enabled = mINI_ReadInteger(Settings, "Main", "Enabled", ENABLED_ON);
	HasRaceArgument = IsCommandLineArgumentPresent("race") || IsCommandLineArgumentPresent("career"); // GVR's arcade race flow

	// Boot
	SkipDongleCheck = ReadBool(Settings, "Boot", "SkipDongleCheck", true);
	BootToFrontEnd = ReadBool(Settings, "Boot", "BootToFrontEnd", true);
	LanguageSelect = ReadBool(Settings, "Boot", "LanguageSelect", false);
	LoadAnyLanguage = ReadBool(Settings, "Resources", "LoadAnyLanguage", true);
	LanguageFormats = ReadBool(Settings, "Resources", "LanguageFormats", true);
	FallbackToEnglishMovies = mINI_ReadInteger(Settings, "Resources", "FallbackToEnglishMovies", FALLBACKMOVIES_NTSC);
	if (FallbackToEnglishMovies < FALLBACKMOVIES_OFF || FallbackToEnglishMovies > FALLBACKMOVIES_PAL) FallbackToEnglishMovies = FALLBACKMOVIES_NTSC;
	FallbackToEnglishSubs = ReadBool(Settings, "Resources", "FallbackToEnglishSubs", false);

	// Fonts language mods made for PC don't have. Without the section, the defaults; an empty one replaces nothing.
	FontReplacements.clear();
	if (!Settings.has("FontReplacements"))
	{
		FontReplacements.push_back({ FEHashUpper("ARIALBLACK"), FEHashUpper("FONT_NFS_TITLE") });
		FontReplacements.push_back({ FEHashUpper("SOFACHROME"), FEHashUpper("FONT_NFS_BODY") });
		FontReplacements.push_back({ FEHashUpper("FONT_IMPACTHUD"), FEHashUpper("FONT_NFS_BODY") });
	}
	else for (auto const& Entry : Settings["FontReplacements"])
	{
		std::string Replacement = ReadString(Settings, "FontReplacements", Entry.first.c_str(), "");
		if (!Entry.first.empty() && !Replacement.empty()) FontReplacements.push_back({ FEHashUpper(Entry.first.c_str()), FEHashUpper(Replacement.c_str()) });
	}
	PCSplashScreen = ReadBool(Settings, "Boot", "PCSplashScreen", true);
	SplashScreenStartPrompt = ReadBool(Settings, "Boot", "SplashScreenStartPrompt", false);
	SplashScreenHDBlurb = ReadBool(Settings, "Boot", "SplashScreenHDBlurb", true);
	UseConsoleBootSequence = ReadBool(Settings, "Boot", "UseConsoleBootSequence", false);
	UseConsoleFEngObjects = ReadBool(Settings, "Display", "UseConsoleFEngObjects", false);

	// Race
	ReturnToFrontEnd = ReadBool(Settings, "Race", "ReturnToFrontEnd", true);
	PCRaceLogic = ReadBool(Settings, "Race", "PCRaceLogic", true);
	PCAISkill = ReadBool(Settings, "Race", "PCAISkill", true);
	PCRaceProgress = ReadBool(Settings, "Race", "PCRaceProgress", true);
	PCTriggers = ReadBool(Settings, "Race", "PCTriggers", true);
	TriggerAvailability = PCTriggers; // One key for both
//	TollboothIconFix = ReadBool(Settings, "Race", "TollboothIconFix", false);
	PCChaseCamera = mINI_ReadInteger(Settings, "Race", "PCChaseCamera", PCCAMERA_EXCEPT_ARCADECAREER);
	if (PCChaseCamera < PCCAMERA_OFF || PCChaseCamera > PCCAMERA_ALWAYS) PCChaseCamera = PCCAMERA_EXCEPT_ARCADECAREER;
	HoodCamera = mINI_ReadInteger(Settings, "Race", "HoodCamera", PCCAMERA_EXCEPT_ARCADECAREER);
	if (HoodCamera < PCCAMERA_OFF || HoodCamera > PCCAMERA_ALWAYS) HoodCamera = PCCAMERA_EXCEPT_ARCADECAREER;
	NoAutoReset = ReadBool(Settings, "Race", "NoAutoReset", true);
	NoCatchUp = ReadBool(Settings, "Race", "NoCatchUp", false);
	SpawnWingmen = ReadBool(Settings, "Race", "SpawnWingmen", true);
	RacerGoals = ReadBool(Settings, "Race", "RacerGoals", true);
	FinishCamera = ReadBool(Settings, "Race", "FinishCamera", true);
	FinalizeRaceStats = ReadBool(Settings, "Race", "FinalizeRaceStats", true);
	AdaptiveDifficulty = ReadBool(Settings, "Race", "AdaptiveDifficulty", true);
	StopMasterTimer = ReadBool(Settings, "Race", "StopMasterTimer", true);
	PCIntroNIS = ReadBool(Settings, "Race", "PCIntroNIS", true);
	PCPostRaceResults = ReadBool(Settings, "Race", "PCPostRaceResults", true);
	ReleaseBrakesAfterRace = ReadBool(Settings, "Race", "ReleaseBrakesAfterRace", true);
	PCDriftPhysics = ReadBool(Settings, "Race", "PCDriftPhysics", true);
	DriftOpponents = ReadBool(Settings, "Race", "DriftOpponents", true);
	CanyonDriftMultiplier = ReadBool(Settings, "Race", "CanyonDriftMultiplier", true);
	DriftTooSlow = ReadBool(Settings, "Race", "DriftTooSlow", true);
	StopCarOnReset = ReadBool(Settings, "Race", "StopCarOnReset", true);
	AutoReverse = ReadBool(Settings, "Race", "AutoReverse", true);
	SpeedBreaker = ReadBool(Settings, "Race", "SpeedBreaker", true);

	// GvrTuning
	DisableCarOverrideIni = mINI_ReadInteger(Settings, "GvrTuning", "DisableCarOverrideIni", CAROVERRIDE_DISABLED);
	if (DisableCarOverrideIni < CAROVERRIDE_ON || DisableCarOverrideIni > CAROVERRIDE_ONLY_CAR) DisableCarOverrideIni = CAROVERRIDE_DISABLED;
	DisableAIPresetIni = ReadBool(Settings, "GvrTuning", "DisableAIPresetIni", true);
	DisableAIActionIni = ReadBool(Settings, "GvrTuning", "DisableAIActionIni", false);
	DisableSteeringIni = ReadBool(Settings, "GvrTuning", "DisableSteeringIni", false);

	// CustomCars
	DisableBodyLookupIni = ReadBool(Settings, "CustomCars", "DisableBodyLookupIni", false);
	DisablePaintLookupIni = ReadBool(Settings, "CustomCars", "DisablePaintLookupIni", false);
	DisableTireLookupIni = ReadBool(Settings, "CustomCars", "DisableTireLookupIni", false);
	DisableVinylLookupIni = ReadBool(Settings, "CustomCars", "DisableVinylLookupIni", false);

	// Arcade Career
	int ArcadeCareerValue = mINI_ReadInteger(Settings, "ArcadeCareer", "ArcadeCareer", 0);
	ArcadeCareerEnabled = ArcadeCareerValue == 1 || ArcadeCareerValue == 2;
	ACYear2Unlocked = ArcadeCareerValue == 2;
	ACGVRCareerRules = ReadBool(Settings, "ArcadeCareer", "GVRCareerRules", true);
	ACGVRRaceLogic = ReadBool(Settings, "ArcadeCareer", "GVRRaceLogic", true);
	ACDisableAIPresetIni = ReadBool(Settings, "ArcadeCareer", "DisableAIPresetIni", false);
	ACDisableCarOverrideIni = mINI_ReadInteger(Settings, "ArcadeCareer", "DisableCarOverrideIni", CAROVERRIDE_DISABLED);
	if (ACDisableCarOverrideIni < CAROVERRIDE_ON || ACDisableCarOverrideIni > CAROVERRIDE_ONLY_CAR) ACDisableCarOverrideIni = CAROVERRIDE_DISABLED;
	ACEventLaps = ReadBool(Settings, "ArcadeCareer", "EventLaps", true);
	ACEventTraffic = mINI_ReadInteger(Settings, "ArcadeCareer", "EventTraffic", ACEVENT_ON);
	if (ACEventTraffic < ACEVENT_OFF || ACEventTraffic > ACEVENT_RANDOM) ACEventTraffic = ACEVENT_ON;
	// EventOpponents: 0 = the race's own, 1 = the event's, 2 to 19 = that many, -1 to -19 = random from 1 up to that many
	ACEventOpponents = mINI_ReadInteger(Settings, "ArcadeCareer", "EventOpponents", ACEVENT_ON);
	ACEventOpponents = std::clamp(ACEventOpponents, -ACEVENT_MAX_OPPONENTS, ACEVENT_MAX_OPPONENTS);
	ACEventCars = ReadBool(Settings, "ArcadeCareer", "EventCars", true);
	ACCarSelection = mINI_ReadInteger(Settings, "ArcadeCareer", "CarSelection", 0);
	if (ACCarSelection < 0 || ACCarSelection > 2) ACCarSelection = 0;
	ACDriftGoalScores = ReadBool(Settings, "ArcadeCareer", "DriftGoalScores", true);
	ACDifficulty = mINI_ReadInteger(Settings, "ArcadeCareer", "Difficulty", 1);
	if (ACDifficulty < -1 || ACDifficulty > ACDIFFICULTY_RANDOM) ACDifficulty = 1;
	ACCatchUp = mINI_ReadInteger(Settings, "ArcadeCareer", "CatchUp", 1);
	if (ACCatchUp < -1 || ACCatchUp > ACCATCHUP_RANDOM) ACCatchUp = 1;
	ACAutosave = ReadBool(Settings, "ArcadeCareer", "Autosave", true);
	const char* CarListKeys[4] = { "Muscle", "Import", "Exotic", "Extreme" };
	for (int i = 0; i < 4; i++) ACCarLists[i] = ReadString(Settings, "ArcadeCareerCars", CarListKeys[i], "");

	// Audio
	EnableSound = ReadBool(Settings, "Audio", "EnableSound", true);
	RestoreSpeech = ReadBool(Settings, "Audio", "RestoreSpeech", true);
	AudioPoolSize = mINI_ReadInteger(Settings, "Audio", "AudioPoolSize", 64);
	PCRaceMusic = mINI_ReadInteger(Settings, "Audio", "PCRaceMusic", PCRACEMUSIC_OPTION);
	if (PCRaceMusic < PCRACEMUSIC_OFF || PCRaceMusic >= PCRACEMUSIC_COUNT) PCRaceMusic = PCRACEMUSIC_OPTION;
	PCAudioMode = ReadBool(Settings, "Audio", "PCAudioMode", true);
	PauseMenuAudioMode = ReadBool(Settings, "Audio", "PauseMenuAudioMode", true);
	ExtraResources = ReadBool(Settings, "Resources", "RequiredExtraFiles", true);
	OptionalResources = ReadBool(Settings, "Resources", "OptionalExtraFiles", true);
	ExtraLanguageFile = ReadBool(Settings, "Resources", "ExtraLanguageFile", true);

	// Input
	PCKeyboardDefaults = ReadBool(Settings, "Input", "PCKeyboardDefaults", true);
	PCJoystickDefaults = ReadBool(Settings, "Input", "PCJoystickDefaults", true);
	AssignControls = ReadBool(Settings, "Input", "AssignControls", true);
	SaveControlsToIni = ReadBool(Settings, "Input", "SaveControlsToIni", true);

	// HUD
	FixHUD = mINI_ReadInteger(Settings, "HUD", "FixHUD", FIXHUD_ON);
	if (FixHUD < FIXHUD_OFF || FixHUD > FIXHUD_FORCE) FixHUD = FIXHUD_ON;
	if (Settings.has("HUD") && Settings["HUD"].has("HudAspectRatioConstraint")) HudAspectRatioConstraint = ParseHudAspectRatioConstraint(Settings["HUD"]["HudAspectRatioConstraint"]);
	// PlayerName: 0 = GVR's cabinet name, 1 or empty = the profile name, anything else = that name
	std::string PlayerNameValue = ReadString(Settings, "HUD", "PlayerName", "1");
	PlayerName = PlayerNameValue != "0";
	CustomPlayerName = PlayerNameValue == "1" ? "" : PlayerNameValue.substr(0, PLAYERNAME_MAX_LENGTH);
	HideGVRTimer = ReadBool(Settings, "HUD", "HideGVRTimer", true);
	HUDShake = ReadBool(Settings, "HUD", "HUDShake", true);
	PCHUDTimeLeft = ReadBool(Settings, "HUD", "PCHUDTimeLeft", true);
	PCHUDTimerFormat = mINI_ReadInteger(Settings, "HUD", "PCHUDTimerFormat", PCHUDTIMER_PC);
	if (PCHUDTimerFormat < PCHUDTIMER_GVR || PCHUDTimerFormat > PCHUDTIMER_LEADINGZEROES) PCHUDTimerFormat = PCHUDTIMER_PC;
	PCHUDTimeColor = ReadBool(Settings, "HUD", "PCHUDTimeColor", true);
	LocalizedSpeedUnits = ReadBool(Settings, "HUD", "LocalizedSpeedUnits", true);
	PCHUDTimeBonus = ReadBool(Settings, "HUD", "PCHUDGVRTimeBonus", true);
	PCHUDHurryTimer = ReadBool(Settings, "HUD", "PCHUDGVRHurryTimer", true);
	GVRGearDisplay = ReadBool(Settings, "HUD", "GVRGearDisplay", true);
	GVRManualTachometer = GVRGearDisplay; // One key for both
	MinimapIcons = ReadBool(Settings, "HUD", "MinimapIcons", true);
	ScoutTrail = MinimapIcons; // One key for the minimap icons
	MinimapFinishLine = MinimapIcons;
	MinimapFinishLineLapColor = ReadBool(Settings, "HUD", "PCHUDFinishLineColor", true);
	PursuitBreakerIcons = ReadBool(Settings, "HUD", "PursuitBreakerIcons", true);
	AutosaveIconDuration = max(mINI_ReadFloat(Settings, "HUD", "AutosaveIconDuration", 1.5f), 0.0f);
	MinimapRacerColor = ReadBool(Settings, "HUD", "MinimapRacerColor", true);
	PCFNGsMode = mINI_ReadInteger(Settings, "HUD", "PCFNGs", PCFNGS_EXCEPT_ARCADECAREER_HUD);
	PCFNGsEnabled = PCFNGsMode != PCFNGS_OFF;
	WingmanIcons = mINI_ReadInteger(Settings, "HUD", "WingmanIcons", WINGMANICONS_HIDE_AFTER_RACE);
	if (WingmanIcons < WINGMANICONS_GVR || WingmanIcons >= WINGMANICONS_COUNT) WingmanIcons = WINGMANICONS_HIDE_AFTER_RACE;
	BossIcon = mINI_ReadInteger(Settings, "HUD", "BossIcon", BOSSICON_ARCADECAREER);
	if (BossIcon < BOSSICON_OFF || BossIcon > BOSSICON_ALL) BossIcon = BOSSICON_ARCADECAREER;
	CrewMeterAndSplitTimes = mINI_ReadInteger(Settings, "HUD", "CrewMeterAndSplitTimes", CREWMETER_LIVE_NEXT_CHECKPOINT);
	if (CrewMeterAndSplitTimes < CREWMETER_OFF || CrewMeterAndSplitTimes > CREWMETER_LIVE_NEXT_CHECKPOINT) CrewMeterAndSplitTimes = CREWMETER_LIVE_NEXT_CHECKPOINT;
	HideMotionPrompt = ReadBool(Settings, "HUD", "HideMotionPrompt", true);
	NOSHint = mINI_ReadInteger(Settings, "HUD", "NOSHint", NOSHINT_HASNOS);
	if (NOSHint < NOSHINT_OFF || NOSHint > NOSHINT_ALWAYS) NOSHint = NOSHINT_HASNOS;
	HideProgressFlyIn = ReadBool(Settings, "HUD", "HideProgressFlyIn", false);

	// Profile
	EnableMemcard = ReadBool(Settings, "Profile", "EnableMemcard", true);
	// SaveFolder: empty, 0 or 1 = the default
	SaveFolder = ReadString(Settings, "Profile", "SaveFolder", SAVEFOLDER_DEFAULT);
	if (SaveFolder.empty() || SaveFolder == "0" || SaveFolder == "1") SaveFolder = SAVEFOLDER_DEFAULT;
	SaveFolderName = SaveFolder.c_str();
	DefaultCarStable = ReadBool(Settings, "Profile", "DefaultCarStable", true);
	ProfileFixes = ReadBool(Settings, "Profile", "ProfileFixes", true);
	OnlineRewardCards = mINI_ReadInteger(Settings, "Profile", "OnlineRewardCards", 1);
	OnlineRewardCardsCode = ReadString(Settings, "Profile", "OnlineRewardCardsCode", "notimpossible");
	for (char& c : OnlineRewardCardsCode) c = (char)tolower((unsigned char)c); // Case insensitive

	// Display
	BetterVideoOptions = ReadBool(Settings, "Display", "BetterVideoOptions", true);
	DisplayResX = mINI_ReadInteger(Settings, "Display", "ResX", -1);
	DisplayResY = mINI_ReadInteger(Settings, "Display", "ResY", -1);
	DisplayWindowMode = mINI_ReadInteger(Settings, "Display", "WindowMode", -1);
	if (DisplayWindowMode >= WINDOWMODE_COUNT) DisplayWindowMode = WINDOWMODE_FULLSCREEN;
	WindowPositionX = mINI_ReadInteger(Settings, "Display", "WindowPositionX", INT_MIN);
	WindowPositionY = mINI_ReadInteger(Settings, "Display", "WindowPositionY", INT_MIN);
	WindowPositionSet = WindowPositionX != INT_MIN && WindowPositionY != INT_MIN;
	FixFOV = ReadBool(Settings, "Display", "FixFOV", false);
	FOVScaling = mINI_ReadInteger(Settings, "Display", "FOVScaling", FOVSCALING_ORIGINAL);
	HeadlightViews = mINI_ReadInteger(Settings, "Display", "HeadlightViews", HEADLIGHTVIEWS_PLAYER);
	if (HeadlightViews < HEADLIGHTVIEWS_OFF || HeadlightViews >= HEADLIGHTVIEWS_COUNT) HeadlightViews = HEADLIGHTVIEWS_PLAYER;
	DepthOfField = mINI_ReadInteger(Settings, "Display", "DepthOfField", DEPTHOFFIELD_ON);
	if (DepthOfField < DEPTHOFFIELD_GVR || DepthOfField >= DEPTHOFFIELD_COUNT) DepthOfField = DEPTHOFFIELD_ON;
	DepthOfFieldFalloffScale = mINI_ReadFloat(Settings, "Display", "DepthOfFieldFalloffScale", DEPTHOFFIELD_GVR_FALLOFF_SCALE);
	if (DepthOfFieldFalloffScale <= 0.0f) DepthOfFieldFalloffScale = DEPTHOFFIELD_GVR_FALLOFF_SCALE;
	TimeOfDayLighting = ReadBool(Settings, "Display", "TimeOfDayLighting", true);
	RandomTimeOfDay = ReadBool(Settings, "TimeOfDay", "RandomTime", true);
	StopTimeOfDayWhenPaused = ReadBool(Settings, "TimeOfDay", "StopWhenPaused", true);
	TimeOfDayPreview = ReadBool(Settings, "TimeOfDay", "Preview", true);
	PauseBlur = mINI_ReadInteger(Settings, "Display", "PauseBlur", PAUSEBLUR_ON);
	if (PauseBlur < PAUSEBLUR_OFF || PauseBlur >= PAUSEBLUR_COUNT) PauseBlur = PAUSEBLUR_ON;
	PauseBlurStrength = max(mINI_ReadFloat(Settings, "Display", "PauseBlurStrength", 1.0f), 0.0f);
	FullScreenBackgrounds = mINI_ReadInteger(Settings, "Display", "FullScreenBackgrounds", FULLSCREENBACKGROUNDS_STRETCH);
	if (FullScreenBackgrounds < 0 || FullScreenBackgrounds >= FULLSCREENBACKGROUNDS_COUNT) FullScreenBackgrounds = FULLSCREENBACKGROUNDS_STRETCH;
	MotionBlur = mINI_ReadInteger(Settings, "Display", "MotionBlur", MOTIONBLUR_PC);
	if (MotionBlur < MOTIONBLUR_GVR || MotionBlur >= MOTIONBLUR_COUNT) MotionBlur = MOTIONBLUR_PC;
	MotionBlurStrength = max(mINI_ReadFloat(Settings, "Display", "MotionBlurStrength", 1.0f), 0.0f);
	PCCarCameraZoomLimit = mINI_ReadInteger(Settings, "Display", "PCCarCameraZoomLimit", CARCAMERAZOOMLIMIT_PC_LARGE_TRAFFIC_GVR);
	if (PCCarCameraZoomLimit < CARCAMERAZOOMLIMIT_GVR || PCCarCameraZoomLimit >= CARCAMERAZOOMLIMIT_COUNT) PCCarCameraZoomLimit = CARCAMERAZOOMLIMIT_PC_LARGE_TRAFFIC_GVR;
	RearViewMirrorAndPIP = ReadBool(Settings, "Display", "RearViewMirrorAndPIP", true);
	GVRHUDNoMirrorAndPIP = ReadBool(Settings, "HUD", "GVRHUDNoMirrorAndPIP", true);
	NISLoadingScreen = ReadBool(Settings, "Display", "NISLoadingScreen", true);
	LoadingScreens = mINI_ReadInteger(Settings, "Display", "LoadingScreens", LOADINGSCREENS_PC_EXCEPT_ARCADE);
	if (LoadingScreens < LOADINGSCREENS_GVR || LoadingScreens > LOADINGSCREENS_PC) LoadingScreens = LOADINGSCREENS_PC_EXCEPT_ARCADE;
	GVRLoadingScreenPick = mINI_ReadInteger(Settings, "Display", "GVRLoadingScreenPick", GVRLOADINGSCREENPICK_EVERY_LOAD);
	if (GVRLoadingScreenPick < GVRLOADINGSCREENPICK_ONCE || GVRLoadingScreenPick > GVRLOADINGSCREENPICK_EVERY_LOAD) GVRLoadingScreenPick = GVRLOADINGSCREENPICK_EVERY_LOAD;

	// Time of Day
	TimeOfDaySettings& TOD = TimeOfDayValues;
	TOD.GameLook = std::clamp(mINI_ReadFloat(Settings, "TimeOfDay", "GameLook", TOD.GameLook), 0.01f, 0.99f);
	TOD.LightMin = max(mINI_ReadFloat(Settings, "TimeOfDay", "LightMin", TOD.LightMin), 0.0f);
	TOD.LightMax = max(mINI_ReadFloat(Settings, "TimeOfDay", "LightMax", TOD.LightMax), 0.0f);
	TOD.FogMin = max(mINI_ReadFloat(Settings, "TimeOfDay", "FogMin", TOD.FogMin), 0.0f);
	TOD.FogMax = max(mINI_ReadFloat(Settings, "TimeOfDay", "FogMax", TOD.FogMax), 0.0f);
	TOD.FogGreyMin = std::clamp(mINI_ReadFloat(Settings, "TimeOfDay", "FogGreyMin", TOD.FogGreyMin), 0.0f, 1.0f);
	TOD.FogGreyMax = std::clamp(mINI_ReadFloat(Settings, "TimeOfDay", "FogGreyMax", TOD.FogGreyMax), 0.0f, 1.0f);
	TOD.RandomMin = std::clamp(mINI_ReadFloat(Settings, "TimeOfDay", "RandomMin", TOD.RandomMin), 0.0f, 1.0f);
	TOD.RandomMax = std::clamp(mINI_ReadFloat(Settings, "TimeOfDay", "RandomMax", TOD.RandomMax), 0.0f, 1.0f);
	if (TOD.RandomMin > TOD.RandomMax) std::swap(TOD.RandomMin, TOD.RandomMax);
	TOD.FEMin = std::clamp(mINI_ReadFloat(Settings, "TimeOfDay", "FEMin", TOD.FEMin), 0.0f, 1.0f);
	TOD.FEMax = std::clamp(mINI_ReadFloat(Settings, "TimeOfDay", "FEMax", TOD.FEMax), 0.0f, 1.0f);
	if (TOD.FEMin > TOD.FEMax) std::swap(TOD.FEMin, TOD.FEMax);
	TOD.WorldMin = std::clamp(mINI_ReadFloat(Settings, "TimeOfDay", "WorldMin", TOD.WorldMin), 0.0f, 1.0f);
	TOD.WorldMax = std::clamp(mINI_ReadFloat(Settings, "TimeOfDay", "WorldMax", TOD.WorldMax), 0.0f, 1.0f);
	if (TOD.WorldMin > TOD.WorldMax) std::swap(TOD.WorldMin, TOD.WorldMax);
	TOD.OptionMin = std::clamp(mINI_ReadFloat(Settings, "TimeOfDay", "OptionMin", TOD.OptionMin), 0.0f, 1.0f);
	TOD.OptionMax = std::clamp(mINI_ReadFloat(Settings, "TimeOfDay", "OptionMax", TOD.OptionMax), 0.0f, 1.0f);
	if (TOD.OptionMin > TOD.OptionMax) std::swap(TOD.OptionMin, TOD.OptionMax);
	TOD.OptionStep = std::clamp(mINI_ReadFloat(Settings, "TimeOfDay", "OptionStep", TOD.OptionStep), 0.001f, 1.0f);
	if (TOD.OptionMax - TOD.OptionMin < TOD.OptionStep) { TOD.OptionMin = 0.0f; TOD.OptionMax = 1.0f; } // A slider needs some range

	// HD Content Support
	HDFontSupport = ReadBool(Settings, "HDContentSupport", "HDFontSupport", true);
	HDCursorSupport = ReadBool(Settings, "HDContentSupport", "HDCursorSupport", true);

	LightFlares = mINI_ReadInteger(Settings, "Display", "LightFlares", LIGHTFLARES_PC);
	if (LightFlares < LIGHTFLARES_GVR || LightFlares >= LIGHTFLARES_COUNT) LightFlares = LIGHTFLARES_PC;

	// HD Reflections
	HDReflections = ReadBool(Settings, "HDReflections", "Enabled", true);
	HDR.AutoRes = ReadBool(Settings, "HDReflections", "AutoRes", HDR.AutoRes);
	HDR.CubemapScale = mINI_ReadFloat(Settings, "HDReflections", "CubemapScale", HDR.CubemapScale);
	HDR.PIPScale = mINI_ReadFloat(Settings, "HDReflections", "PIPScale", HDR.PIPScale);
	HDR.MirrorScale = mINI_ReadFloat(Settings, "HDReflections", "MirrorScale", HDR.MirrorScale);
	HDR.RoadScale = mINI_ReadFloat(Settings, "HDReflections", "RoadScale", HDR.RoadScale);
	HDR.OldGPUCompatibility = ReadBool(Settings, "HDReflections", "OldGPUCompatibility", HDR.OldGPUCompatibility);
	HDR.FECubemapRes = std::clamp((int)mINI_ReadInteger(Settings, "HDReflections", "FECubemapRes", HDR.FECubemapRes), (int)0, (int)4096);
	HDR.CubemapRes = std::clamp((int)mINI_ReadInteger(Settings, "HDReflections", "CubemapRes", HDR.CubemapRes), (int)16, (int)8192);
	HDR.PIPRes = std::clamp((int)mINI_ReadInteger(Settings, "HDReflections", "PIPRes", HDR.PIPRes), (int)16, (int)8192);
	HDR.MirrorResX = std::clamp((int)mINI_ReadInteger(Settings, "HDReflections", "MirrorResX", HDR.MirrorResX), (int)0, (int)8192);
	HDR.MirrorResY = std::clamp((int)mINI_ReadInteger(Settings, "HDReflections", "MirrorResY", HDR.MirrorResY), (int)0, (int)8192);
	HDR.RoadResX = std::clamp((int)mINI_ReadInteger(Settings, "HDReflections", "RoadResX", HDR.RoadResX), (int)0, (int)8192);
	HDR.RoadResY = std::clamp((int)mINI_ReadInteger(Settings, "HDReflections", "RoadResY", HDR.RoadResY), (int)0, (int)8192);
	HDR.ImproveReflectionLOD = ReadBool(Settings, "HDReflections", "ImproveReflectionLOD", HDR.ImproveReflectionLOD);
	HDR.RestoreDetails = std::clamp((int)mINI_ReadInteger(Settings, "HDReflections", "RestoreDetails", HDR.RestoreDetails), (int)HDR_DETAILS_OFF, (int)HDR_DETAILS_MIRROR_PARTICLES);
	HDR.ReflectionContrast = std::clamp((int)mINI_ReadInteger(Settings, "HDReflections", "ReflectionContrast", HDR.ReflectionContrast), (int)HDR_CONTRAST_OFF, (int)HDR_CONTRAST_PS3);
	HDR.AlignmentFix = ReadBool(Settings, "HDReflections", "AlignmentFix", HDR.AlignmentFix);
	HDR.AspectRatioFix = ReadBool(Settings, "HDReflections", "AspectRatioFix", HDR.AspectRatioFix);
	HDR.FECubemapFix = ReadBool(Settings, "HDReflections", "FECubemapFix", HDR.FECubemapFix);
	HDR.ForceEnvironmentMap = std::clamp((int)mINI_ReadInteger(Settings, "HDReflections", "ForceEnvironmentMap", HDR.ForceEnvironmentMap), (int)0, (int)5);
	HDR.TrueFlareSize = std::clamp((int)mINI_ReadInteger(Settings, "HDReflections", "TrueFlareSize", HDR.TrueFlareSize), (int)HDR_FLARESIZE_OFF, (int)HDR_FLARESIZE_MIRROR);
	HDR.CopFlareScale = mINI_ReadFloat(Settings, "HDReflections", "CopFlareScale", HDR.CopFlareScale);
	HDR.RestoreSkybox = ReadBool(Settings, "HDReflections", "RestoreSkybox", HDR.RestoreSkybox);
	HDR.EnableMirror = ReadBool(Settings, "HDReflections", "EnableMirror", HDR.EnableMirror);
	HDR.RealFrontEndReflections = ReadBool(Settings, "HDReflections", "RealFrontEndReflections", HDR.RealFrontEndReflections);
	HDR.ReflectionBlurStrength = mINI_ReadFloat(Settings, "HDReflections", "ReflectionBlurStrength", HDR.ReflectionBlurStrength);
	HDR.VehicleReflectionBrightness = mINI_ReadFloat(Settings, "HDReflections", "VehicleReflectionBrightness", HDR.VehicleReflectionBrightness);
	HDR.ReplaceVisualTreatmentIG = std::clamp((int)mINI_ReadInteger(Settings, "HDReflections", "ReplaceVisualTreatmentIG", HDR.ReplaceVisualTreatmentIG), (int)0, (int)3);
	HDR.ReplaceVisualTreatmentFE = std::clamp((int)mINI_ReadInteger(Settings, "HDReflections", "ReplaceVisualTreatmentFE", HDR.ReplaceVisualTreatmentFE), (int)0, (int)3);
	HDR.TrafficSignFix = ReadBool(Settings, "HDReflections", "TrafficSignFix", HDR.TrafficSignFix);
	HDR.DisableFlareRotation = ReadBool(Settings, "HDReflections", "DisableFlareRotation", HDR.DisableFlareRotation);
	HDR.RealisticChrome = ReadBool(Settings, "HDReflections", "RealisticChrome", HDR.RealisticChrome);
	KeepUniqueBootTexturesLoaded = ReadBool(Settings, "Display", "KeepUniqueBootTexturesLoaded", false);

	// Video options
	VideoOptionBrightness = ReadBool(Settings, "VideoOptions", "Brightness", true);
	VideoOptionScreenScale = ReadBool(Settings, "VideoOptions", "ScreenScale", true);
	VideoOptionScreenPositionX = ReadBool(Settings, "VideoOptions", "ScreenPositionX", true);
	VideoOptionScreenPositionY = ReadBool(Settings, "VideoOptions", "ScreenPositionY", true);
	VideoOptionTimeOfDay = ReadBool(Settings, "VideoOptions", "TimeOfDay", true);
	VideoOptionWidescreen = ReadBool(Settings, "VideoOptions", "Widescreen", true);

	// InterfaceOptions
	InterfaceOptionLanguage = ReadBool(Settings, "InterfaceOptions", "Language", true);

	// Fixes
	AltTabFix = ReadBool(Settings, "Fixes", "AltTabFix", true);
	RoadReflectionFix = ReadBool(Settings, "Fixes", "RoadReflectionFix", true);
	MovieCrashFix = ReadBool(Settings, "Fixes", "MovieCrashFix", true);
	MovieStallFix = ReadBool(Settings, "Fixes", "MovieStallFix", true);
	GVRStartLineFix = ReadBool(Settings, "Fixes", "GVRStartLineFix", true);
	AudioOptionsCrashFix = ReadBool(Settings, "Fixes", "AudioOptionsCrashFix", true);
	FreeRoamLoadingFix = ReadBool(Settings, "Fixes", "FreeRoamLoadingFix", true);
	ProfileLoadCrashFix = ReadBool(Settings, "Fixes", "ProfileLoadCrashFix", true);
	ExitCrashFix = ReadBool(Settings, "Fixes", "ExitCrashFix", true);
	NeverReboot = ReadBool(Settings, "Fixes", "NeverReboot", true);
	FrontEndStutterFix = ReadBool(Settings, "Fixes", "FrontEndStutterFix", true);
	CrashHandler = ReadBool(Settings, "Fixes", "CrashHandler", true);
	CarSelectFilters = ReadBool(Settings, "Fixes", "CarSelectFilters", true);
	ACArcadePresets = ReadBool(Settings, "CarSelect", "ArcadePresets", true);
	CarSelectDebugCategory = ReadBool(Settings, "CarSelect", "DebugCategory", false);
	CarSelectCrewCategory = ReadBool(Settings, "CarSelect", "CrewCategory", false);
	CarSelectCarLotCategory = ReadBool(Settings, "CarSelect", "CarLotCategory", false);
	CarLoaderHangFix = ReadBool(Settings, "Fixes", "CarLoaderHangFix", true);
	GVRCheckpointDataReload = ReadBool(Settings, "Fixes", "GVRCheckpointDataReload", true);
	GVRRaceProgressReset = ReadBool(Settings, "Fixes", "GVRRaceProgressReset", true);
	GVRPlayerCarClass = ReadBool(Settings, "Fixes", "GVRPlayerCarClass", true);
	SpeechCacheShutdownFix = ReadBool(Settings, "Fixes", "SpeechCacheShutdownFix", true);
	PhotoModeControls = ReadBool(Settings, "Input", "PhotoModeControls", true);
	CrewMemberWinFix = ReadBool(Settings, "Fixes", "WingmanFix", true);
	CrewRaceFix = CrewMemberWinFix; // One key for both
	PositionalAudioNaNFix = ReadBool(Settings, "Fixes", "PositionalAudioNaNFix", true);
	TrackStreamerUnloadFix = mINI_ReadInteger(Settings, "Fixes", "TrackStreamerUnloadFix", TRACKSTREAMERUNLOAD_ON);
	IslandGridFix = ReadBool(Settings, "Fixes", "IslandGridFix", true);
	PCPerfectLaunch = ReadBool(Settings, "Fixes", "PerfectLaunch", true);
	NoResetAtGo = ReadBool(Settings, "Fixes", "NoResetAtGo", true);
	NoCurveBraking = ReadBool(Settings, "Fixes", "NoCurveBraking", false);
	CollisionSweepNaNFix = ReadBool(Settings, "Fixes", "CollisionSweepNaNFix", true);
	NotifyRaceFinishedCrashFix = ReadBool(Settings, "Fixes", "NotifyRaceFinishedCrashFix", true);
	CrewVehicleLoadedFix = ReadBool(Settings, "Fixes", "CrewVehicleLoadedFix", true);
	CarUnloadCrashFix = ReadBool(Settings, "Fixes", "CarUnloadCrashFix", true);
	EATraxOffFix = ReadBool(Settings, "Fixes", "EATraxOffFix", true);

	// ScreenPrintf
	DoScreenPrintf = ReadBool(Settings, "ScreenPrintf", "Enabled", false);
	ScreenPrintfFrameRate = ReadBool(Settings, "ScreenPrintf", "FrameRate", true);
	ScreenPrintfPosition = ReadBool(Settings, "ScreenPrintf", "Position", true);
	ScreenPrintfMemory = ReadBool(Settings, "ScreenPrintf", "Memory", true);
	ScreenPrintfFEPackage = ReadBool(Settings, "ScreenPrintf", "FEPackage", true);
	ScreenPrintfLoadingTime = ReadBool(Settings, "ScreenPrintf", "LoadingTime", true);
	ScreenPrintfMovies = ReadBool(Settings, "ScreenPrintf", "Movies", true);
	ScreenPrintfMovieTime = ReadBool(Settings, "ScreenPrintf", "MovieTime", true);
	ScreenPrintfNIS = ReadBool(Settings, "ScreenPrintf", "NIS", true);
	ScreenPrintfPursuit = ReadBool(Settings, "ScreenPrintf", "Pursuit", true);
	ScreenPrintfFESounds = ReadBool(Settings, "ScreenPrintf", "FESounds", false);
	ScreenPrintfVehicleSurface = ReadBool(Settings, "ScreenPrintf", "VehicleSurface", true);
	ScreenPrintfDebugCamera = ReadBool(Settings, "ScreenPrintf", "DebugCamera", true);

	// Misc
	WriteSettingsToFile = ReadBool(Settings, "Misc", "WriteSettingsToFile", false);
	CustomUserFilesDirectoryInGameDir = ReadString(Settings, "Misc", "CustomUserFilesDirectoryInGameDir", "");
	if (CustomUserFilesDirectoryInGameDir == "0") CustomUserFilesDirectoryInGameDir.clear();
	ScreenshotLocation = mINI_ReadInteger(Settings, "Misc", "ScreenshotLocation", SCREENSHOTLOCATION_GAME);
	if (ScreenshotLocation < SCREENSHOTLOCATION_GAME || ScreenshotLocation > SCREENSHOTLOCATION_PICTURES_SAVEFOLDER) ScreenshotLocation = SCREENSHOTLOCATION_GAME;
	ScreenshotFormat = mINI_ReadInteger(Settings, "Misc", "ScreenshotFormat", SCREENSHOTFORMAT_JPG);
	if (ScreenshotFormat < 0 || ScreenshotFormat >= NUM_SCREENSHOTFORMATS) ScreenshotFormat = SCREENSHOTFORMAT_JPG;
	ScreenshotDelay = mINI_ReadInteger(Settings, "Misc", "ScreenshotDelay", SCREENSHOTDELAY_DEFAULT);
	if (ScreenshotDelay < 0) ScreenshotDelay = 0;
	CursorMode = mINI_ReadInteger(Settings, "Misc", "Cursor", CURSOR_INGAME);
	DisableTakeover = ReadBool(Settings, "Misc", "DisableTakeover", false);
	UnlockAllThings = ReadBool(Settings, "Misc", "UnlockAllThings", false);
	UnlockAllCars = ReadBool(Settings, "Misc", "UnlockAllCars", false);
	ForceCollectorsEdition = ReadBool(Settings, "Misc", "ForceCollectorsEdition", true);
	DebugCarCustomize = ReadBool(Settings, "Misc", "DebugCarCustomize", false);
	SkippableMovies = ReadBool(Settings, "Misc", "SkippableMovies", true);

	// Debug
	DebugLogEnabled = ReadBool(Settings, "Debug", "DebugLog", true);
	AudioTrace = ReadBool(Settings, "Debug", "AudioTrace", true);
	ACArcadePresetsUnlockAll = ReadBool(Settings, "Debug", "UnlockAllArcadePresets", false);
	ShowEventID = ReadBool(Settings, "Debug", "ShowEventID", false);
	CameraShake = mINI_ReadFloat(Settings, "Race", "CameraShake", 1.0f);
	KeepVolumeOptions = ReadBool(Settings, "Audio", "KeepVolumeOptions", true);
	WheelForceFeedback = ReadBool(Settings, "Input", "WheelForceFeedback", true);
	PCInputPausing = ReadBool(Settings, "Input", "PCInputPausing", true);
	RoofBeacon = mINI_ReadInteger(Settings, "Race", "RoofBeacon", 0);
	if (RoofBeacon < 0 || RoofBeacon > 4) RoofBeacon = 0;
	DebugCameras = mINI_ReadInteger(Settings, "Debug", "DebugCameras", DEBUGCAMERAS_OFF);
	if (DebugCameras < DEBUGCAMERAS_OFF || DebugCameras > DEBUGCAMERAS_WATCHCARHUD) DebugCameras = DEBUGCAMERAS_OFF;

	// With -race or -career, keep GVR's arcade race flow: only the video settings, the settings saving and the fixes for problems the arcade has too
	if (Enabled == ENABLED_ON && HasRaceArgument)
	{
		BootToFrontEnd = false;
		LanguageSelect = false;
		InterfaceOptionLanguage = false;
		LoadAnyLanguage = false;
		LanguageFormats = false;
		FallbackToEnglishSubs = false;
		FallbackToEnglishMovies = FALLBACKMOVIES_OFF;
		PCSplashScreen = false;
		SplashScreenStartPrompt = false;
		SplashScreenHDBlurb = false;
		UseConsoleBootSequence = false;
		UseConsoleFEngObjects = false;

		ReturnToFrontEnd = false;
		PCRaceLogic = false;
		PCAISkill = false;
		PCRaceProgress = false;
		PCTriggers = false;
		TriggerAvailability = false;
//		TollboothIconFix = false;
		PCChaseCamera = PCCAMERA_OFF;
		HoodCamera = PCCAMERA_OFF;
		NoAutoReset = false;
		SpawnWingmen = false;
		RacerGoals = false;
		FinishCamera = false;
		FinalizeRaceStats = false;
		AdaptiveDifficulty = false;
		StopMasterTimer = false;
		PCIntroNIS = false;
		PCPostRaceResults = false;
		ReleaseBrakesAfterRace = false;
		PCDriftPhysics = false;
		DriftOpponents = false;
		CanyonDriftMultiplier = false;
		DriftTooSlow = false;
		StopCarOnReset = false;
		AutoReverse = false;
		SpeedBreaker = false;

		DisableCarOverrideIni = CAROVERRIDE_ON;
		DisableAIPresetIni = false;
		DisableAIActionIni = false;
		DisableSteeringIni = false;
		DisableBodyLookupIni = false;
		DisablePaintLookupIni = false;
		DisableTireLookupIni = false;
		DisableVinylLookupIni = false;
		ArcadeCareerEnabled = false;
		ACGVRRaceLogic = false;
		ACEventCars = false;
		ACCarSelection = 0;
		ACDriftGoalScores = false;
		ACDifficulty = -1;
		ACCatchUp = -1;
		ACAutosave = false;
		ACArcadePresets = false;
		ACArcadePresetsUnlockAll = false;
		ShowEventID = false;
		DebugCameras = DEBUGCAMERAS_OFF;
		CameraShake = 0.0f;
		KeepVolumeOptions = false;
		WheelForceFeedback = false;
		PCInputPausing = false;
		RoofBeacon = 1; // GVR's
		OnlineRewardCards = 0;
		CarSelectFilters = false;
		CarSelectDebugCategory = false;
		CarSelectCrewCategory = false;
		CarSelectCarLotCategory = false;
		CarLoaderHangFix = false;
		GVRCheckpointDataReload = false;
		GVRRaceProgressReset = false;
		GVRPlayerCarClass = false;
		SpeechCacheShutdownFix = false;
		CrewMemberWinFix = false;
		CrewRaceFix = false;
		PositionalAudioNaNFix = false;
		TrackStreamerUnloadFix = TRACKSTREAMERUNLOAD_OFF;
		IslandGridFix = false;
		PCPerfectLaunch = false;
		NoResetAtGo = false;
		NoCurveBraking = false;
		NoCatchUp = false;
		CollisionSweepNaNFix = false;
		NotifyRaceFinishedCrashFix = false;
		CrewVehicleLoadedFix = false;
		CarUnloadCrashFix = false;
		EATraxOffFix = false;
		MovieStallFix = false;
		GVRStartLineFix = false;
		SkippableMovies = false;

		AudioPoolSize = 32; // The game's size
		PCRaceMusic = PCRACEMUSIC_OFF;
		PCAudioMode = false;
		PauseMenuAudioMode = false;
		ExtraResources = false;
		OptionalResources = false;
		ExtraLanguageFile = false;
		EnableSound = false; // GVR's setup sets the sound flags with -race
		RestoreSpeech = false;

		PCKeyboardDefaults = false;
		PCJoystickDefaults = false;
		AssignControls = false;
		SaveControlsToIni = false;
		PhotoModeControls = false;

		PlayerName = false;
		HideGVRTimer = false;
		HUDShake = false;
		PCHUDTimeLeft = false;
		PCHUDTimerFormat = PCHUDTIMER_GVR;
		PCHUDTimeColor = false;
		LocalizedSpeedUnits = false;
		PCHUDTimeBonus = false;
		PCHUDHurryTimer = false;
		GVRGearDisplay = false;
		GVRManualTachometer = false;
		MinimapIcons = false;
		ScoutTrail = false;
		MinimapFinishLine = false;
		MinimapFinishLineLapColor = false;
		PursuitBreakerIcons = false;
		AutosaveIconDuration = 0.0f;
		MinimapRacerColor = false;
		PCFNGsEnabled = false;
		PCFNGsMode = PCFNGS_OFF;
		WingmanIcons = WINGMANICONS_GVR;
		BossIcon = BOSSICON_GVR;
		CrewMeterAndSplitTimes = CREWMETER_OFF;
		HideMotionPrompt = false;
		NOSHint = NOSHINT_ALWAYS;
		HideProgressFlyIn = false;

		EnableMemcard = false;
		ProfileFixes = false;
		DefaultCarStable = false;

		AudioOptionsCrashFix = false;
		FreeRoamLoadingFix = false;
		ProfileLoadCrashFix = false;

		HeadlightViews = HEADLIGHTVIEWS_OFF;
		PauseBlur = PAUSEBLUR_OFF;
		FullScreenBackgrounds = FULLSCREENBACKGROUNDS_OFF;
		TimeOfDayLighting = false;
		RandomTimeOfDay = false;
		StopTimeOfDayWhenPaused = false;
		TimeOfDayPreview = false;
		MotionBlur = MOTIONBLUR_GVR;
		HDFontSupport = false;
		HDCursorSupport = false;
		HDReflections = false;
		LightFlares = LIGHTFLARES_GVR;
		RoadReflectionFix = false;
		PCCarCameraZoomLimit = CARCAMERAZOOMLIMIT_GVR;
		RearViewMirrorAndPIP = false;
		GVRHUDNoMirrorAndPIP = false;
		LoadingScreens = LOADINGSCREENS_GVR;
		NISLoadingScreen = false;
		GVRLoadingScreenPick = GVRLOADINGSCREENPICK_ONCE;
		KeepUniqueBootTexturesLoaded = false;
		DoScreenPrintf = false;
		DisableTakeover = true;
		UnlockAllThings = true; // GVR's
		ForceCollectorsEdition = false;
		DebugCarCustomize = false;

		DebugLogEnabled = false;
		AudioTrace = false;
	}
}
