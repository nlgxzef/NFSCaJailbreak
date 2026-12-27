#include "stdafx.h"
#include "CodeCaves.h"
#include "DALIDs.h"
#include <random>
#include "ArcadeCareer.h"
#include "CustomStrings.h"
#include "Settings.h"
#include "UserProfile.h"
#include "VideoSettings.h"
#include "DebugLog.h"
#include "ScreenPrintf.h"
#include "PCFNGs.h"
#include "ArcadePresets.h"
#include "Game.h"
#include "GRaceStatus.h"
#include "GvrCheckpointManager.h"
#include "MemcardManager.h"
#include "CarSelectFilters.h"
#include "DALManager.h"
#include "FECarSelectStateManager.h"
#include "FEMemcardStateManager.h"
#include "IconOption.h"
#include "MenuScreen.h"

PatchGroup GVRRaceLogicPatches;

// The PC race logic patches, and the Lua binding of Game.NotifyCheckpointReached that has to match them
static void SetPCRaceLogic(bool On)
{
	GVRRaceLogicPatches.Set(On);
	if (PCRaceLogic) Game_BindNotifyCheckpointReached(On);
}

namespace ArcadeCareer
{
	bool Active = false;
	int Year = 0;

	ArcadeCareerEvent Events[ARCADECAREER_EVENTS];
	static bool Completed[ARCADECAREER_YEARS][ARCADECAREER_EVENTS];
	static float Best[ARCADECAREER_YEARS][ARCADECAREER_EVENTS]; // Best race time in seconds, or best points (GOAL_POINTS); 0 = none
	static std::string LoadedProfile; // Completion file of this profile is in Completed

	// The race started from the list (until the next race or the list shows up again)
	static int RaceYear = -1;
	int RaceEvent = -1;
	bool RaceRulesApplied = false;
	static const char* SavedGvrRaceName = nullptr;
	static bool SavedGvrCareerArg = false;
	static const char* SavedGvrCachedRaceName = nullptr;
	static std::string RaceCar; // Preset car the running race gave the player (random from the area's list, or picked in the car select)
	static std::string RaceCarKey; // CarSelection: "0x" + vehicle key of a picked car that isn't a preset (the race uses the quick race car)

	// CarSelection: the car select opened for an Arcade Career event, until the list shows up again
	static int CarSelectArea = -1; // Area whose list the Arcade Presets category shows, -1 = none
	static int SavedQuickRaceCar = -1; // DAL_FEVEHICLE_QUICK_RACE_CAR_HANDLE before it, restored afterwards
	static std::string CarUsed[ARCADECAREER_YEARS][ARCADECAREER_EVENTS]; // Preset car of the saved result
	static const char* GetPresetCarName(const std::string& PresetName);

	static Hash LockedStringHash = 0; // GVR_AC_LOCKED_* for the locked event the screen asked about last

	static const char* AreaNames[ARCADECAREER_AREAS] = { "MUSCLE", "IMPORT", "EXOTIC", "EXTREME" };
	const int TrafficDensities[4] = { 0, 30, 60, 100 }; // GVR's TRAFFIC_NONE, LIGHT, MEDIUM, HEAVY (sub_659CA0)

	// Patches the Arcade Career rules switch per race: original bytes, and whether the global option has it on
	struct RulePatch
	{
		DWORD Address;
		DWORD Target;
		BYTE Original[5];

		void Capture() { memcpy(Original, (void*)Address, 5); }
		void Set(bool On)
		{
			if (On) injector::MakeJMP(Address, Target, true);
			else injector::WriteMemoryRaw(Address, Original, 5, true);
		}
	};

	static RulePatch AIPresetPatch = { ADDR(0x5E2BD8), ADDR(0x5E2C6A) }; // DisableAIPresetIni (GRacerInfo::CreateVehicle)
	static RulePatch CarOverridePatches[2] = { { ADDR(0x6965FC), ADDR(0x69663E) }, { ADDR(0x696D85), ADDR(0x696DEB) } }; // DisableCarOverrideIni (PVehicle::Construct)

	static Hash StringHash(const char* Key) { return GetCustomStringHash(Key); }

	static int EventIndex(int Area, int Stage, int Race) { return Area * ARCADECAREER_STAGES * ARCADECAREER_RACES + Stage * ARCADECAREER_RACES + Race; }
	static Hash MakeEventHash(int EventYear, int Index) { return ARCADECAREER_EVENT_HASH | (EventYear << 8) | Index; }

	bool IsEventHash(Hash EventHash)
	{
		if ((EventHash & 0xFFFF0000) != ARCADECAREER_EVENT_HASH) return false;
		int EventYear = (EventHash >> 8) & 0xFF;
		int Index = EventHash & 0xFF;
		return EventYear < ARCADECAREER_YEARS && Index < ARCADECAREER_EVENTS && Events[Index].Valid;
	}

	static int HashYear(Hash EventHash) { return (EventHash >> 8) & 0xFF; }
	ArcadeCareerEvent& HashEvent(Hash EventHash) { return Events[EventHash & 0xFF]; }

	// --- GvrTuning\CarbonCareer.txt ---

	// "do not modify" AREA STAGE CAREER_1 RACE CAREER_2 TRACK LAPS GOAL TARGET NUM_AI AI_LIST TRAFFIC RAIN REWARD1 REWARD2 (tab separated)
	static std::string CleanName(std::string Name)
	{
		std::string Result;
		for (char c : Name)
		{
			if (c == '"') continue;
			if ((BYTE)c == 0x92) c = '\''; // Windows-1252 apostrophe
			if (c == ' ' && !Result.empty() && Result.back() == ' ') continue;
			Result += c;
		}
		while (!Result.empty() && Result.back() == ' ') Result.pop_back();
		while (!Result.empty() && Result.front() == ' ') Result.erase(0, 1);
		return Result;
	}

	static void LoadEvents()
	{
		std::ifstream File(GameDirectory / "GvrTuning" / "CarbonCareer.txt", std::ios::binary);
		std::string Line;
		while (std::getline(File, Line))
		{
			if (!Line.empty() && Line.back() == '\r') Line.pop_back();
			if (Line.rfind("CAREER:", 0) != 0) continue;

			std::vector<std::string> Columns;
			size_t Start = 0;
			while (true)
			{
				size_t Tab = Line.find('\t', Start);
				Columns.push_back(Line.substr(Start, Tab == std::string::npos ? std::string::npos : Tab - Start));
				if (Tab == std::string::npos) break;
				Start = Tab + 1;
			}
			if (Columns.size() < 16) continue;

			int Area = -1;
			for (int i = 0; i < ARCADECAREER_AREAS; i++) if (Columns[1] == AreaNames[i]) Area = i;
			int Stage = atoi(Columns[2].c_str()) - 1;
			int Race = atoi(Columns[4].c_str()) - 1;
			if (Area < 0 || Stage < 0 || Stage >= ARCADECAREER_STAGES || Race < 0 || Race >= ARCADECAREER_RACES) continue;

			ArcadeCareerEvent& Event = Events[EventIndex(Area, Stage, Race)];
			Event.Valid = true;
			Event.Area = Area;
			Event.Stage = Stage;
			Event.Race = Race;
			strncpy_s(Event.Track, Columns[6].c_str(), _TRUNCATE);
			Event.Laps = atoi(Columns[7].c_str()); // GVR reads it as an integer too
			Event.Goal = Columns[8] == "GOAL_TIME" ? ARCADECAREER_GOAL_TIME : Columns[8] == "GOAL_POINTS" ? ARCADECAREER_GOAL_POINTS : ARCADECAREER_GOAL_WIN;
			Event.Target = atoi(Columns[9].c_str());
			Event.NumAI = atoi(Columns[10].c_str());
			strncpy_s(Event.AIList, Columns[11].c_str(), _TRUNCATE);
			Event.Traffic = Columns[12] == "TRAFFIC_LIGHT" ? 1 : Columns[12] == "TRAFFIC_MEDIUM" ? 2 : Columns[12] == "TRAFFIC_HEAVY" ? 3 : 0;
			Event.Rain = Columns[13] == "YES";
			strncpy_s(Event.Reward[0], Columns[14].c_str(), _TRUNCATE);
			strncpy_s(Event.Reward[1], Columns[15].c_str(), _TRUNCATE);

			for (int y = 0; y < ARCADECAREER_YEARS; y++)
			{
				char Key[64];
				sprintf_s(Key, "GVR_AC_%s_%d_%d_Y%d", AreaNames[Area], Stage + 1, Race + 1, y + 1);
				Event.NameHash[y] = AddCustomString(Key, CleanName(Columns[y == 0 ? 3 : 5]).c_str());
			}
		}
	}

	// --- Completion file: <save folder>\<prefix><profile>\ArcadeCareer.ini, next to the profile (<prefix><profile>\<prefix><profile>) ---

	static std::string GetProfileName()
	{
		UserProfile* Profile = GetUserProfile(0);
		return Profile && Profile->mName[0] ? std::string(Profile->mName, strnlen(Profile->mName, sizeof(Profile->mName))) : std::string();
	}

	static std::filesystem::path GetCompletionFile(const std::string& ProfileName)
	{
		std::filesystem::path Folder = GetSaveFolder();
		if (Folder.empty()) return {};
		const char* Prefix = GetLocalizedString(MEMCARD_PROFILE_PREFIX); // MemcardManager::GetSaveTypePrefix (0x52C7A0) for a profile
		return Folder / (std::string(Prefix ? Prefix : "") + ProfileName) / "ArcadeCareer.ini";
	}

	// [Year1]
	// MUSCLE.1.1 = 1          (completed)
	// MUSCLE.1.1.Time = 185.32 (best time in seconds; .Points = best points for points events)
	// Keys are read case-insensitively (mINI writes the ones it adds in lower case); other keys and comments are kept.
	static std::string EventKey(int Index)
	{
		char Key[32];
		sprintf_s(Key, "%s.%d.%d", AreaNames[Events[Index].Area], Events[Index].Stage + 1, Events[Index].Race + 1);
		return Key;
	}

	static const char* BestSuffix(int Index, bool Other = false) { return (Events[Index].Goal == ARCADECAREER_GOAL_POINTS) != Other ? ".Points" : ".Time"; }

	void LoadCompletion()
	{
		std::string ProfileName = GetProfileName();
		if (ProfileName == LoadedProfile) return;

		memset(Completed, 0, sizeof(Completed));
		memset(Best, 0, sizeof(Best));
		for (auto& YearCars : CarUsed) for (auto& Car : YearCars) Car.clear();
		LoadedProfile = ProfileName;
		if (ProfileName.empty()) return;

		mINI::INIStructure Progress;
		if (!mINI::INIFile(GetCompletionFile(ProfileName)).read(Progress)) return;
		for (int y = 0; y < ARCADECAREER_YEARS; y++)
		{
			std::string Section = "Year" + std::to_string(y + 1);
			if (!Progress.has(Section)) continue;
			auto& Keys = Progress[Section];
			for (int i = 0; i < ARCADECAREER_EVENTS; i++)
			{
				if (!Events[i].Valid) continue;
				std::string Key = EventKey(i);
				if (Keys.has(Key)) Completed[y][i] = atof(Keys[Key].c_str()) != 0.0;
				std::string BestKey = Key + BestSuffix(i); // A best of the other kind (the event's goal changed) doesn't count
				if (Keys.has(BestKey)) Best[y][i] = (float)atof(Keys[BestKey].c_str());
				if (Keys.has(Key + ".Car")) CarUsed[y][i] = Keys[Key + ".Car"];
			}
		}
	}

	// The profile folder is about to be deleted (MemcardManager::Delete): its progress file goes first, and a loaded progress of that profile is forgotten so it isn't written back
	void DeleteCompletion(const char* EntryName)
	{
		std::filesystem::path Folder = GetSaveFolder();
		if (Folder.empty()) return;
		std::filesystem::path Path = Folder / EntryName / "ArcadeCareer.ini";
		std::filesystem::path TempPath = Path;
		TempPath += ".tmp";
		std::error_code Error;
		for (auto& File : { Path, TempPath })
		{
			if (!std::filesystem::exists(File, Error)) continue;
			std::filesystem::remove(File, Error);
			DebugLog("ArcadeCareer: deleted %s%s", File.string().c_str(), Error ? (" failed: " + Error.message()).c_str() : "");
		}

		const char* Prefix = GetLocalizedString(MEMCARD_PROFILE_PREFIX);
		if (!LoadedProfile.empty() && _stricmp((std::string(Prefix ? Prefix : "") + LoadedProfile).c_str(), EntryName) == 0)
		{
			memset(Completed, 0, sizeof(Completed));
			memset(Best, 0, sizeof(Best));
			for (auto& YearCars : CarUsed) for (auto& Car : YearCars) Car.clear();
			LoadedProfile.clear();
		}
	}

	// Written to a temporary file next to it, which then replaces it, so a crash while saving can't leave it half written
	static void SaveCompletion()
	{
		if (LoadedProfile.empty()) return;

		std::filesystem::path Path = GetCompletionFile(LoadedProfile);
		if (Path.empty()) return;
		std::filesystem::path TempPath = Path;
		TempPath += ".tmp";
		std::error_code Error;
		std::filesystem::create_directories(Path.parent_path(), Error);

		// Start from the current file, so mINI keeps its comments and the keys this version doesn't know
		mINI::INIStructure Progress;
		if (std::filesystem::exists(Path, Error))
		{
			if (!mINI::INIFile(Path).read(Progress) || !std::filesystem::copy_file(Path, TempPath, std::filesystem::copy_options::overwrite_existing, Error))
			{
				DebugLog("ArcadeCareer: can't read %s, progress not saved", Path.string().c_str());
				return;
			}
		}
		else
		{
			std::ofstream Header(TempPath, std::ios::binary | std::ios::trunc);
			Header << "; NFSCaJailbreak Arcade Career progress\r\n"
				"; [YearN] AREA.Stage.Race = 1 when completed, AREA.Stage.Race.Time = best time in seconds, AREA.Stage.Race.Points = best points, AREA.Stage.Race.Car = preset car of that result\r\n";
			if (!Header) return;
		}

		for (int y = 0; y < ARCADECAREER_YEARS; y++)
		{
			auto& Keys = Progress["Year" + std::to_string(y + 1)];
			for (int i = 0; i < ARCADECAREER_EVENTS; i++)
			{
				if (!Events[i].Valid || !Completed[y][i]) continue;
				std::string Key = EventKey(i);
				Keys[Key] = "1";
				if (Best[y][i] > 0.0f)
				{
					char Value[32];
					sprintf_s(Value, Events[i].Goal == ARCADECAREER_GOAL_POINTS ? "%.0f" : "%.2f", Best[y][i]);
					Keys[Key + BestSuffix(i)] = Value;
					Keys.remove(Key + BestSuffix(i, true)); // The event's goal changed: the old kind of best goes
				}
				if (!CarUsed[y][i].empty()) Keys[Key + ".Car"] = CarUsed[y][i];
			}
		}

		if (!mINI::INIFile(TempPath).write(Progress))
		{
			DebugLog("ArcadeCareer: can't write %s, progress not saved", TempPath.string().c_str());
			return;
		}
		std::filesystem::rename(TempPath, Path, Error); // Replaces the old file
		if (Error) DebugLog("ArcadeCareer: can't replace %s (%s), progress is in %s", Path.string().c_str(), Error.message().c_str(), TempPath.string().c_str());
	}

	// --- Unlocks: Year 2 after all of Year 1, stage N after every race of stage N - 1 in the same area ---

	static bool IsYearComplete(int EventYear)
	{
		for (int i = 0; i < ARCADECAREER_EVENTS; i++) if (Events[i].Valid && !Completed[EventYear][i]) return false;
		return true;
	}

	static bool IsUnlocked(int EventYear, int Index, Hash* LockedString = nullptr)
	{
		if (UnlockAllThings) return true;
		if (EventYear > 0 && !ACYear2Unlocked && !IsYearComplete(EventYear - 1))
		{
			if (LockedString) *LockedString = StringHash("GVR_AC_LOCKED_YEAR");
			return false;
		}

		ArcadeCareerEvent& Event = Events[Index];
		if (Event.Stage == 0) return true;
		for (int r = 0; r < ARCADECAREER_RACES; r++)
		{
			int Previous = EventIndex(Event.Area, Event.Stage - 1, r);
			if (Events[Previous].Valid && !Completed[EventYear][Previous])
			{
				if (LockedString) *LockedString = StringHash("GVR_AC_LOCKED_STAGE");
				return false;
			}
		}
		return true;
	}

	// --- Rules ---

	static void SetRulePatches(bool DisableAIPreset, int CarOverride)
	{
		AIPresetPatch.Set(DisableAIPreset);
		for (auto& Patch : CarOverridePatches) Patch.Set(CarOverride == CAROVERRIDE_DISABLED);
		if (CarOverride == CAROVERRIDE_DISABLED) GvrCarOverrides_Reset(); // Nothing from the last race's inis
	}

	// Arcade Career's own rules for the race about to start
	static void ApplyRaceRules(int EventYear, int Index)
	{
		ArcadeCareerEvent& Event = Events[Index];

		if (ACGVRCareerRules)
		{
			// GVR's -career state: career HUD (goal, race number), the event's rain, career AI lists and boss reward cars, GVR's goal check
			static bool TableLoaded = false;
			if (!TableLoaded)
			{
				GvrLoadCarbonCareer();
				TableLoaded = true;
			}

			*(bool*)_GvrCareerMode = true;
			*(int*)_GvrCareerArea = Event.Area;
			*(int*)_GvrCareerYear = EventYear + 1;
			*(int*)_GvrCareerStage = Event.Stage;
			*(int*)_GvrCareerRace = Event.Race;
			SavedGvrRaceName = *(const char**)_GvrRaceName;
			*(const char**)_GvrRaceName = Event.Track;
			SavedGvrCachedRaceName = *(const char**)_GvrCachedRaceName;
			SavedGvrCareerArg = *(bool*)_GvrCareerArg; // Without it GVR's race name is stale: no checkpoint group (666 s timer), no laps, no finish
			*(bool*)_GvrCareerArg = true;

			// GVR's race logic: race timer with checkpoint time awards, GVR checkpoints and finish, time left counter (needs the GVR race name above for its banners)
			if (ACGVRRaceLogic) SetPCRaceLogic(false);
		}

		SetRulePatches(ACDisableAIPresetIni, ACDisableCarOverrideIni);
		RaceRulesApplied = true;
		PCFNGs_ApplyPackageChoice(); // GVR's HUD with PCFNGs = 1
	}

	// Back to the main game's rules
	void RestoreRules()
	{
		if (!RaceRulesApplied) return;

		if (ACGVRCareerRules)
		{
			*(bool*)_GvrCareerMode = false;
			*(const char**)_GvrRaceName = SavedGvrRaceName;
			*(bool*)_GvrCareerArg = SavedGvrCareerArg;
			*(const char**)_GvrCachedRaceName = SavedGvrCachedRaceName;
		}
		SetPCRaceLogic(true);
		*(bool*)_GvrUseBannerStart = false; // Only a new GRaceCustom cleared them: the next race would take its start and finish from this race's banners
		*(bool*)_GvrUseBannerFinish = false;

		SetRulePatches(DisableAIPresetIni, DisableCarOverrideIni);
		RaceRulesApplied = false;
		PCFNGs_ApplyPackageChoice();
	}

	bool IsRaceActive() { return RaceRulesApplied; }
	int GetCarOverrideMode() { return RaceRulesApplied ? ACDisableCarOverrideIni : DisableCarOverrideIni; }
	int GetPointsTarget() { return RaceRulesApplied && RaceEvent >= 0 && Events[RaceEvent].Goal == ARCADECAREER_GOAL_POINTS ? Events[RaceEvent].Target : 0; }

	static bool AutosaveRequest = false;
	bool TakeAutosaveRequest() { bool Request = AutosaveRequest; AutosaveRequest = false; return Request; }

	bool UsesGVRTimer() { return RaceRulesApplied && ACGVRCareerRules && ACGVRRaceLogic && *(int*)_GvrRaceTime_Limit != GVR_NO_CHECKPOINTS_TIME; }

	float GetGVRTimeLeft()
	{
		GRaceStatus* RaceStatus = GetRaceStatus();
		float Left = (float)*(int*)_GvrRaceTime_Limit - (RaceStatus ? (float)GRaceStatus_GetRaceTime(RaceStatus) : 0.0f);
		return Left > 0.0f ? Left : 0.0f;
	}

	// GVR's goal check (sub_5E5B20): finishing position 1, race time within the target or more points than the target.
	// Result: the race time in seconds, or the points (GOAL_POINTS).
	static bool IsGoalMet(ArcadeCareerEvent& Event, bool PlayerWon, float* Result)
	{
		*Result = 0.0f;
		void* Racer = GetPlayerRacer(1);
		if (!Racer) return Event.Goal == ARCADECAREER_GOAL_WIN && PlayerWon;
		int RacerIndex = ((int(__thiscall*)(void*))(*(void***)Racer)[7])(Racer);

		float Time = 0.0f;
		DALManager_GetFloat((void*)_gTheDALManager, DAL_RACER_RACE_TIME, &Time, RacerIndex, -1, -1); // Race time
		*Result = Time;

		switch (Event.Goal)
		{
		case ARCADECAREER_GOAL_TIME:
			return Time > 0.0f && Time <= (float)Event.Target;
		case ARCADECAREER_GOAL_POINTS:
		{
			int Points = 0;
			DALManager_GetInt((void*)_gTheDALManager, DAL_RACER_DRIFT_TOTAL_POINTS, &Points, RacerIndex, -1, -1);
			*Result = (float)Points;
			return Points > Event.Target;
		}
		default:
		{
			int Position = 0;
			DALManager_GetInt((void*)_gTheDALManager, DAL_RACER_POSITION, &Position, RacerIndex, -1, -1);
			// A GVR DNF isn't a win, even in first place: a race that ended at the start left everyone on the grid with the player first
			bool DNF = Time >= GVR_DNF_RACE_TIME;
			if (!DNF && (Position == 1 || PlayerWon)) return true;
			// A crew member's win counts like vanilla: the game's own check, as some GVR flows pass false to the post race screen.
			// The winner must have finished: with the player as a DNF, the game's check can pick the player.
			GRaceStatus* RaceStatus = GetRaceStatus();
			if (!RaceStatus || !GRaceStatus_GetPlayerWon(RaceStatus)) return false;
			return !DNF || !GRacerInfo_IsGVRDNF(GRaceStatus_GetWinningPlayerInfo());
		}
		}
	}

	void OnRaceEnd(bool PlayerWon)
	{
		if (RaceEvent < 0) return;

		ArcadeCareerEvent& Event = Events[RaceEvent];
		float Result = 0.0f;
		if (!IsGoalMet(Event, PlayerWon, &Result)) return;

		float& EventBest = Best[RaceYear][RaceEvent];
		bool Better = Result > 0.0f && (EventBest <= 0.0f || (Event.Goal == ARCADECAREER_GOAL_POINTS ? Result > EventBest : Result < EventBest));
		if (Completed[RaceYear][RaceEvent] && !Better) return;

		Completed[RaceYear][RaceEvent] = true;
		if (Better) EventBest = Result;
		if (!RaceCar.empty()) CarUsed[RaceYear][RaceEvent] = RaceCar;
		else if (!RaceCarKey.empty()) CarUsed[RaceYear][RaceEvent] = RaceCarKey;
		SaveCompletion();
		AutosaveRequest = true;
	}

	// The game's race time format for the current language ("1:23.45" in English)
	static void FormatRaceTime(char* Buffer, size_t Size, float Seconds)
	{
		char Text[32] = {};
		int Ticks = (int)(Seconds * 4000.0f + 0.5f); // Timer: 4000 ticks a second
		Timer_PrintToString(&Ticks, Text, 0);
		strcpy_s(Buffer, Size, Text);
	}

	// The color a script of the object sets (its color track's base key)
	static void SetScriptColor(FEObject* Object, Hash ScriptID, const FEColor& Color)
	{
		if (!Object) return;
		FELIST_FOR(Object->Scripts, FEScript, Script)
		{
			if (Script->ID != ScriptID) continue;
			FEKeyTrack* Track = Script->pTracks;
			for (unsigned int i = 0; Track && i < Script->TrackCount; i++, Track++)
				if (Track->LongOffset == FETRACK_COLOR) memcpy(Track->BaseKey.Val, &Color, sizeof(Color));
		}
	}

	// FeChallengeSeries looks: no medal images and tier arrows, tile frames in the info panel's outline color
	static void SetScreenLooks(const char* Package)
	{
		for (Hash Hidden : { FEOBJECT_MEDAL_ICONS, FEOBJECT_TILE_ARROWS_1, FEOBJECT_TILE_ARROWS_2 })
		{
			FEObject* Object = (FEObject*)FEngFindObject(Package, Hidden);
			if (Object) FEObject_SetVisible(Object, false);
		}

		// The first tile's lock is behind the screen: LOCKED_ICON1 ends up at depth -99 (the other locks at 65 - 250) and FEngine doesn't draw anything at 0 or less.
		// It gets the fourth tile's depth and color (same column, so the same group depth).
		FEObject* FirstLock = (FEObject*)FEngFindObject(Package, FEOBJECT_GROUP_LOCK_1);
		FEObject* FourthLock = (FEObject*)FEngFindObject(Package, FEOBJECT_GROUP_LOCK_4);
		if (FirstLock && FirstLock->pData && FourthLock && FourthLock->pData && FirstLock->pData->Pos.z != FourthLock->pData->Pos.z)
		{
			FEVector3 Position = FirstLock->pData->Pos;
			Position.z = FourthLock->pData->Pos.z;
			FEObject_SetPosition(FirstLock, &Position, false);
			FEColor LockColor = FourthLock->pData->Col;
			FEObject_SetColor(FirstLock, &LockColor, false);
		}

		const FEColor FrameColor = FECOLOR_INFO_OUTLINE;
		for (int i = 1; i <= FEOBJECT_TILE_FRAMES; i++)
		{
			char Name[16];
			sprintf_s(Name, "FRAME_%d", i);
			FEObject* Object = (FEObject*)FEngFindObject(Package, FEHashUpper(Name));
			if (Object) FEObject_SetColor(Object, &FrameColor, false);
		}

		// Completed tiles: ChallengeSlot::Update restarts CELL_1_n's COMPLETE and CHECK_MARK_n's SHOW script on every update (cursor moves),
		// and their color tracks put the tier colors back over a color set after it. The scripts get the Arcade Career colors instead,
		// and every check mark the same star texture (the column's bronze/silver/gold star tinted to different blues and greens).
		FEColor CellColor = FECOLOR_INFO_OUTLINE;
		CellColor.a = FECOLOR_COMPLETED_CELL_ALPHA;
		const FEColor StarColor = FECOLOR_COMPLETED_STAR;
		for (int i = 1; i <= FEOBJECT_TILE_FRAMES; i++)
		{
			char Name[16];
			sprintf_s(Name, "CELL_1_%d", i);
			SetScriptColor((FEObject*)FEngFindObject(Package, FEHashUpper(Name)), FESCRIPT_COMPLETE, CellColor);
			sprintf_s(Name, "CHECK_MARK_%d", i);
			FEObject* CheckMark = (FEObject*)FEngFindObject(Package, FEHashUpper(Name));
			SetScriptColor(CheckMark, FESCRIPT_SHOW, StarColor);
			if (CheckMark) FEImage_SetTextureHash(CheckMark, TEXTURE_STARS_SILVER);
		}
	}

	// Info panel lines for an Arcade Career event: car type, stage, car (DAL 16015), status
	static void RefreshEventInfo(const char* Package, ChallengeDatum* Datum)
	{
		Hash EventHash = Datum->m_eventHash;
		int EventYear = HashYear(EventHash);
		int Index = EventHash & 0xFF;
		ArcadeCareerEvent& Event = HashEvent(EventHash);

		const char* Area = GetLocalizedString_Hook(StringHash((std::string("GVR_AC_AREA_") + AreaNames[Event.Area]).c_str()));
		FEngPrintf(Package, FEOBJECT_MEDAL_TEXT, "%s", Area);
		FEngPrintf(Package, FEOBJECT_MEDAL_TEXT_SHADOW, "%s", Area);

		FEngPrintf(Package, FEOBJECT_CHALLENGE_TYPE, GetLocalizedString_Hook(LANGHASH_STAGE), Event.Stage + 1);

		if (ACEventCars) FEngPrintf(Package, FEOBJECT_CAR, GetLocalizedString_Hook(StringHash("GVR_AC_RANDOM_CAR")), Area); // "Random MUSCLE Car": each race picks the car
		for (Hash CarLine : { (Hash)FEOBJECT_CAR_LINE, (Hash)FEOBJECT_CAR_LINE_BACKGROUND }) // CarSelection: the car is picked before the race
		{
			FEObject* Object = (FEObject*)FEngFindObject(Package, CarLine);
			if (Object) FEObject_SetVisible(Object, ACCarSelection == 0);
		}

		FEngPrintf(Package, FEOBJECT_REWARD_HEADER, "%s", GetLocalizedString_Hook(Event.Goal == ARCADECAREER_GOAL_POINTS ? LANGHASH_SCORE : LANGHASH_TIME)); // FEngSetLanguageHash looks the string up without the custom strings
		float EventBest = Best[EventYear][Index];
		if (!Completed[EventYear][Index]) FEngPrintf(Package, FEOBJECT_REWARD_VALUE, "%s", GetLocalizedString_Hook(StringHash("GVR_AC_NOT_COMPLETED")));
		else if (EventBest <= 0.0f) FEngPrintf(Package, FEOBJECT_REWARD_VALUE, "%s", GetLocalizedString_Hook(LANGHASH_COMPLETED));
		else if (Event.Goal == ARCADECAREER_GOAL_POINTS) FEngPrintf(Package, FEOBJECT_REWARD_VALUE, "%.0f", EventBest);
		else
		{
			char Time[32];
			FormatRaceTime(Time, sizeof(Time), EventBest);
			FEngPrintf(Package, FEOBJECT_REWARD_VALUE, "%s", Time);
		}
		// Second line: the car of that result
		const char* CarName = Completed[EventYear][Index] ? GetPresetCarName(CarUsed[EventYear][Index]) : "";
		if (*CarName)
		{
			char Status[128];
			if (!Completed[EventYear][Index]) Status[0] = 0;
			else if (EventBest <= 0.0f) strcpy_s(Status, GetLocalizedString_Hook(LANGHASH_COMPLETED));
			else if (Event.Goal == ARCADECAREER_GOAL_POINTS) sprintf_s(Status, "%.0f", EventBest);
			else FormatRaceTime(Status, sizeof(Status), EventBest);
			FEngPrintf(Package, FEOBJECT_REWARD_VALUE, "%s^%s", Status, CarName);
		}
		FEObject* RewardLines = (FEObject*)FEngFindObject(Package, FEOBJECT_REWARD_LINES);
		if (RewardLines) FEObject_SetVisible(RewardLines, true);
	}

	void OnRefreshHeader(ArrayScroller* Scroller)
	{
		if (!Active) return;
		const char* Package = ((MenuScreen*)((BYTE*)Scroller - sizeof(MenuScreen)))->PackageFilename;
		SetScreenLooks(Package);

		ChallengeDatum* Datum = (ChallengeDatum*)Scroller->currentDatum;
		if (Datum && IsEventHash(Datum->m_eventHash)) RefreshEventInfo(Package, Datum);
	}

	// Event cars: preset car lists per area ([ArcadeCareerCars], built-in when empty), each event always gets the same car of its area's list
	static std::vector<std::string> CarLists[ARCADECAREER_AREAS];
	static bool CarListsReady = false;

	// Built-in lists: GVR's preset AI cars of each area; Extreme takes their RacingTier 3 cars (attributes.bin, Attribulina)
	static const char* BuiltInCars[ARCADECAREER_AREAS] =
	{
		"presetMuscle1, presetMuscle2, presetMuscle3, presetMuscle4, presetMuscle5, presetMuscle6, presetMuscle7, presetMuscle8, presetMuscle9, presetMuscle10, presetMuscle11, presetMuscle12, presetMuscle13",
		"presetTuner1, presetTuner2, presetTuner3, presetTuner4, presetTuner5, presetTuner6, presetTuner7, presetTuner8, presetTuner9, presetTuner10, presetTuner11, presetTuner12",
		"presetExotic1, presetExotic2, presetExotic3, presetExotic4, presetExotic5, presetExotic6, presetExotic7, presetExotic8, presetExotic9, presetExotic10, presetExotic11, presetExotic12, presetExotic13, presetExotic14, presetExotic15",
		"presetMuscle1, presetMuscle3, presetMuscle4, presetMuscle5, presetMuscle6, presetMuscle8, presetTuner1, presetTuner2, presetTuner4, presetTuner5, "
		"presetExotic4, presetExotic5, presetExotic8, presetExotic9, presetExotic10, presetExotic11, presetExotic12, presetExotic14",
	};

	// Preset names of a comma separated list that exist in the game
	static std::vector<std::string> ParseCarList(int Area, const std::string& Source)
	{
		std::vector<std::string> List;
		std::string Text = Source.substr(0, Source.find("//"));
		size_t Start = 0;
		while (Start <= Text.size())
		{
			size_t End = Text.find(',', Start);
			if (End == std::string::npos) End = Text.size();
			std::string Name = Text.substr(Start, End - Start);
			size_t First = Name.find_first_not_of(" \t"), Last = Name.find_last_not_of(" \t");
			if (First != std::string::npos)
			{
				Name = Name.substr(First, Last - First + 1);
				if (FindFEPresetCar(FEHashUpper(Name.c_str()))) List.push_back(Name);
				else DebugLog("ArcadeCareer: [ArcadeCareerCars] %s: preset car %s not found", AreaNames[Area], Name.c_str());
			}
			Start = End + 1;
		}
		return List;
	}

	// Writes an area's built-in list to its empty [ArcadeCareerCars] key, so it can be edited
	static void WriteCarList(int Area)
	{
		if (JailbreakSettingsPath.empty() || CarLists[Area].empty()) return;
		const char* Keys[ARCADECAREER_AREAS] = { "Muscle", "Import", "Exotic", "Extreme" };

		std::string Value;
		for (auto& Name : CarLists[Area]) Value += (Value.empty() ? "" : ", ") + Name;

		mINI::INIFile File(JailbreakSettingsPath.string());
		mINI::INIStructure Settings;
		if (!File.read(Settings)) return;
		Settings["ArcadeCareerCars"][Keys[Area]] = Value;
		File.write(Settings);
		ACCarLists[Area] = Value;
	}

	// Lists need the FE preset cars (loaded with the front end), so they're built on first use
	static void BuildCarLists()
	{
		if (CarListsReady) return;
		if (!FindFEPresetCar(FEHashUpper("presetMuscle1"))) return; // Not loaded yet

		for (int a = 0; a < ARCADECAREER_AREAS; a++)
		{
			CarLists[a] = ParseCarList(a, ACCarLists[a]);
			if (CarLists[a].empty())
			{
				CarLists[a] = ParseCarList(a, BuiltInCars[a]);
				WriteCarList(a); // Show the built-in list in the ini, so it can be edited
			}
			DebugLog("ArcadeCareer: %s cars: %d", AreaNames[a], (int)CarLists[a].size());
		}
		CarListsReady = true;
	}

	// A random car of the event area's list for the race about to start (EventCars); restarts keep it
	static void PickRaceCar(int Index)
	{
		RaceCar.clear();
		if (!ACEventCars) return;
		BuildCarLists();
		auto& List = CarLists[Events[Index].Area];
		if (List.empty()) return;

		static std::mt19937 Random(std::random_device{}());
		RaceCar = List[std::uniform_int_distribution<size_t>(0, List.size() - 1)(Random)];
	}

	// Arcade Presets car category: an area's cars once a race of the area is completed, a boss reward car once its event is completed in its year (all with UnlockAllArcadePresets)
	void GetUnlockedPresetCars(std::vector<std::string>& Cars)
	{
		Cars.clear();
		bool UnlockAll = UnlockAllThings || ACArcadePresetsUnlockAll;
		BuildCarLists();
		if (!CarListsReady) return;
		LoadCompletion();

		auto Add = [&Cars](const std::string& Name)
		{
			for (auto& Car : Cars) if (_stricmp(Car.c_str(), Name.c_str()) == 0) return;
			Cars.push_back(Name);
		};

		// CarSelection List: the event area's whole list, unlocked or not. All follows the unlocks like the other categories.
		if (CarSelectArea >= 0 && ACCarSelection == 1)
		{
			for (auto& Name : CarLists[CarSelectArea]) Add(Name);
			return;
		}

		for (int a = 0; a < ARCADECAREER_AREAS; a++)
		{
			bool AreaRaced = UnlockAll;
			for (int i = 0; i < ARCADECAREER_EVENTS && !AreaRaced; i++)
				if (Events[i].Valid && Events[i].Area == a && (Completed[0][i] || Completed[1][i])) AreaRaced = true;
			if (AreaRaced) for (auto& Name : CarLists[a]) Add(Name);
		}

		for (int y = 0; y < ARCADECAREER_YEARS; y++)
		{
			for (int i = 0; i < ARCADECAREER_EVENTS; i++)
			{
				if (!Events[i].Valid || !(Completed[y][i] || UnlockAll)) continue;
				const char* Reward = Events[i].Reward[y];
				if (Reward[0] && FindFEPresetCar(FEHashUpper(Reward))) Add(Reward); // NONE and AI_BOSS_ names aren't preset cars
			}
		}
	}

	PresetCar* GetRaceCar()
	{
		return RaceRulesApplied && RaceEvent >= 0 && !RaceCar.empty() ? FindFEPresetCar(FEHashUpper(RaceCar.c_str())) : nullptr;
	}

	// CarSelection: a picked car that isn't a preset (the quick race car is used, RideInfo without a car type)
	bool UsesQuickRaceCar() { return RaceRulesApplied && RaceEvent >= 0 && RaceCar.empty() && !RaceCarKey.empty(); }

	int GetCarSelectMode() { return CarSelectArea >= 0 ? ACCarSelection : 0; }

	static int GetQuickRaceCar()
	{
		int Handle = -1;
		DALManager_GetInt((void*)_gTheDALManager, DAL_FEVEHICLE_QUICK_RACE_CAR_HANDLE, &Handle, 0, -1, -1);
		return Handle;
	}

	// The car select of an Arcade Career event shows its area's list under Arcade Presets. False: the list is empty (List mode can't pick anything).
	static bool BeginCarSelect(int Area)
	{
		BuildCarLists();
		if (ACCarSelection == 1 && (!CarListsReady || CarLists[Area].empty())) return false;
		if (CarSelectArea < 0) SavedQuickRaceCar = GetQuickRaceCar();
		CarSelectArea = Area;
		ArcadePresets::Sync();
		return true;
	}

	// Back to the unlocked Arcade Presets cars and the quick race car from before
	void EndCarSelect()
	{
		if (CarSelectArea < 0) return;
		CarSelectArea = -1;
		if (SavedQuickRaceCar != -1) DALManager_SetInt((void*)_gTheDALManager, DAL_FEVEHICLE_QUICK_RACE_CAR_HANDLE, SavedQuickRaceCar, 0, -1, -1);
		SavedQuickRaceCar = -1;
		ArcadePresets::Sync();
	}

	// The car picked in the car select (the quick race car) for the race about to start
	static void TakePickedCar()
	{
		RaceCar.clear();
		RaceCarKey.clear();
		int Handle = GetQuickRaceCar();
		if (const char* Preset = ArcadePresets::GetPresetName(Handle))
		{
			RaceCar = Preset;
			return;
		}
		UserProfile* Profile = GetUserProfile(0);
		FECarRecord* CarRecord = Profile && Handle != -1 ? FEPlayerCarDB_GetCarRecordByHandle(&Profile->mCarStable, Handle) : nullptr;
		if (!CarRecord) return;
		char Key[16];
		sprintf_s(Key, "0x%08X", CarRecord->VehicleKey);
		RaceCarKey = Key;
		DebugLog("ArcadeCareer: player car %s (picked)", Key);
	}

	// GVR's checkpoints are the finish and lap lines under its race logic: without them a race can't end
	// GVR's laps come from GvrCheckpointData.hoo (start banner count), not CarbonCareer.txt's LAPS: ce.15.2 is 3 laps there and 1 in the txt.
	// Its finish checkpoint ends the race, so the race's laps must match or the race stops at 99% without a finish.
	static int CheckpointLaps = 0;
	int GetCheckpointLaps() { return CheckpointLaps; }
	void ResetCheckpointLaps() { CheckpointLaps = 0; }

	void OnCheckpointsSetup()
	{
		CheckpointLaps = 0;
		if (RaceEvent >= 0 && RaceRulesApplied && *(int*)_GvrRaceTime_Limit != GVR_NO_CHECKPOINTS_TIME && *(bool*)_GvrIsLoopingRace && *(int*)_GvrNumLaps > 0)
			CheckpointLaps = *(int*)_GvrNumLaps;
		if (RaceEvent >= 0) DebugLog("ArcadeCareer: GVR checkpoints set up, %d laps for the race", CheckpointLaps); // TEMPORARY

		if (!RaceRulesApplied || !ACGVRCareerRules || !ACGVRRaceLogic || *(int*)_GvrRaceTime_Limit != GVR_NO_CHECKPOINTS_TIME) return;
		DebugLog("ArcadeCareer: no GVR checkpoints for %s, the race uses the PC race logic", RaceEvent >= 0 ? Events[RaceEvent].Track : "?");
		SetPCRaceLogic(true);
	}

	// The car name of a preset ("" when unknown)
	static const char* GetPresetCarName(const std::string& PresetName)
	{
		Hash VehicleKey = 0;
		if (PresetName.size() > 2 && PresetName[0] == '0' && (PresetName[1] == 'x' || PresetName[1] == 'X')) VehicleKey = strtoul(PresetName.c_str() + 2, nullptr, 16); // CarSelection: a car that isn't a preset
		else if (PresetCar* Preset = PresetName.empty() ? nullptr : FindFEPresetCar(FEHashUpper(PresetName.c_str()))) VehicleKey = (Hash)Preset->VehicleKey;
		int NameHash = 0;
		if (!VehicleKey || !DALManager_GetInt((void*)_gTheDALManager, DAL_FEVEHICLE_CAR_NAME_HASH_FROM_VEHICLE_KEY, &NameHash, (int)VehicleKey, -1, -1) || !NameHash) return "";
		return GetLocalizedString_Hook((Hash)NameHash);
	}

	void SetTitle()
	{
		FEngPrintf("FeChallengeSeries.fng", FEOBJECT_TITLE, "*%s - %s*", // Asterisks like the game's other titles
			GetLocalizedString_Hook(StringHash("GVR_ARCADE_CAREER")),
			GetLocalizedString_Hook(StringHash(Year == 0 ? "GVR_AC_YEAR_1" : "GVR_AC_YEAR_2")));
	}

	Hash SubstituteString(Hash StringHash)
	{
		// The Challenge Series screen's locked text names a challenge and a medal
		if (Active && StringHash == LANGHASH_CHALLENGE_LOCKED && LockedStringHash) return LockedStringHash;
		return StringHash;
	}

	static Hash GetGoalStringHash(ArcadeCareerEvent& Event, bool Description)
	{
		switch (Event.Goal)
		{
		case ARCADECAREER_GOAL_TIME: return StringHash(Description ? "GVR_AC_DESC_TIME" : "GVR_AC_GOAL_TIME");
		case ARCADECAREER_GOAL_POINTS: return StringHash(Description ? "GVR_AC_DESC_POINTS" : "GVR_AC_GOAL_POINTS");
		default:
			bool Boss = strstr(Event.AIList, "BOSS") != nullptr;
			if (Description) return StringHash(Boss ? "GVR_AC_DESC_BOSS" : "GVR_AC_DESC_WIN");
			return StringHash(Boss ? "GVR_AC_GOAL_BOSS" : "GVR_AC_GOAL_WIN");
		}
	}

	Hash GetRealEventHash(ArcadeCareerEvent& Event) { return GRaceEventIDToKey(Event.Track); }

	// Tile icon string by race type (DALEvent::GetEventIcon leaves Knockout, Checkpoint, Challenge, jump, pursuit and encounter races blank)
	static Hash GetRaceIcon(GRaceParameters* Race)
	{
		const Hash IconCircuit = 0xE9638D3E, IconSprint = 0x2521E5EB, IconDrag = 0xAAAB31E9, IconDrift = 0x00119144;
		const Hash IconTollbooth = 0x554BC453, IconSpeedTrap = 0xA8D75A33, IconCanyon = 0xFEBDFEF3;

		switch (GRaceParameters_GetRaceType(Race))
		{
		case 0: return IconSprint; // P2P
		case 1: case 3: return IconCircuit; // Circuit, Knockout
		case 2: return IconDrag;
		case 4: case 6: return IconTollbooth; // Tollbooth, Checkpoint
		case 5: case 9: case 10: return IconSpeedTrap; // Speed trap, jump to speed trap/milestone
		case 11: case 12: return IconDrift; // Drift, Canyon drift
		case 13: return IconCanyon;
		default: return GRaceParameters_GetIsLoopingRace(Race) ? IconCircuit : IconSprint; // Challenge, pursuit, encounter
		}
	}

	// Temporary diagnostic: each event's race type and track name tag, written once to the debug log
	void LogEventTracks()
	{
		static bool Logged = false;
		if (Logged) return;
		Logged = true;

		for (int i = 0; i < ARCADECAREER_EVENTS; i++)
		{
			ArcadeCareerEvent& Event = Events[i];
			GRaceParameters* Race = GRaceDatabase_GetRaceFromHash(*(void**)_GRaceDatabase, GetRealEventHash(Event));
			if (!Race)
			{
				DebugLog("ArcadeCareer: %d %s: race missing", i, Event.Track);
				continue;
			}
			int Tag = GRaceParameters_GetLocalizationTag(Race);
			const char* Name = SearchLanguageFiles(bStringHashf("TRACK_NAME_%03d_LC", Tag));
			DebugLog("ArcadeCareer: %d %s: type %d, track %03d, name %s", i, Event.Track, GRaceParameters_GetRaceType(Race), Tag, Name ? Name : "(missing)");
		}
	}

	// Challenge Series DAL values for an Arcade Career event
	static bool GetEventInt(Hash EventHash, int ValueID, int* Value)
	{
		int EventYear = HashYear(EventHash);
		int Index = EventHash & 0xFF;
		ArcadeCareerEvent& Event = HashEvent(EventHash);

		switch (ValueID)
		{
		case 16002: // Race type
		{
			GRaceParameters* Race = GRaceDatabase_GetRaceFromHash(*(void**)_GRaceDatabase, GetRealEventHash(Event));
			*Value = Race ? GRaceParameters_GetRaceType(Race) : 0;
			return true;
		}
		case DAL_CHALLENGE_MEDAL_LEVEL: // Medal level (asked right before the locked text). None of bronze (0), silver and gold: no medal scripts, the line shows the car type.
			LockedStringHash = 0;
			IsUnlocked(EventYear, Index, &LockedStringHash);
			*Value = 3;
			return true;
		case 16004: *Value = IsUnlocked(EventYear, Index); return true; // Unlocked
		case 16005: *Value = Completed[EventYear][Index]; return true; // Completed
		case 16006: *Value = GetGoalStringHash(Event, true); return true; // Description
		case 16010: *Value = 1; return true; // Solo (no crew mode dialog)
		case 16014: *Value = Event.Area; return true; // Group
		case 16015: *Value = StringHash((std::string("GVR_AC_AREA_") + AreaNames[Event.Area]).c_str()); return true; // Car name
		case 16016: *Value = Event.NameHash[EventYear]; return true; // Headline (the event type in Challenge Series)
		case 16017: // Tile icon string, by race type
		{
			GRaceParameters* Race = GRaceDatabase_GetRaceFromHash(*(void**)_GRaceDatabase, GetRealEventHash(Event));
			*Value = Race ? GetRaceIcon(Race) : 0;
			return true;
		}
		default: *Value = 0; return true; // Leaderboard, milestone, score type, best points etc.
		}
	}

	static void CaptureRulePatches()
	{
		AIPresetPatch.Capture();
		for (auto& Patch : CarOverridePatches) Patch.Capture();
	}

	void Init()
	{
		CaptureRulePatches();
		LoadEvents();
	}
}

using namespace ArcadeCareer;

// 0x59EA26 (FeMainMenu::AddOptions, after Career)
void __fastcall MainMenu_AddOption_Hook(void* Scroller, void*, void* Option)
{
	hb_MainMenu_AddOption.fun(Scroller, Option);

	void* ArcadeOption = GameMalloc(0x98);
	if (!ArcadeOption) return;
	bool OptionEnabled = true;
	bool Arg4 = false;
	FEIconOption_Construct(ArcadeOption, GetCustomStringHash("GVR_ARCADE_CAREER"), ARCADECAREER_MENU_OPTION, &OptionEnabled, &Arg4);
	hb_MainMenu_AddOption.fun(Scroller, ArcadeOption);
}

// 0x8C5334 (FEMainStateManager vtable, HandleOptionSelected): Arcade Career opens the Challenge Series state manager with the Arcade Career list
int __fastcall MainStateManager_HandleOptionSelected_Hook(void* StateManager, void*, int Option, int Button)
{
	RestoreRules();
	EndCarSelect();
	RaceEvent = -1;

	if (Option == ARCADECAREER_MENU_OPTION)
	{
		Active = true;
		LoadCompletion();
		if (Year > 0 && !IsYearComplete(0) && !UnlockAllThings && !ACYear2Unlocked) Year = 0;
		Option = 2; // Challenge Series
	}
	else if (Option == 2) Active = false;

	return hb_MainStateManager_HandleOptionSelected.fun(StateManager, Option, Button);
}

// 0x5C77C1 (FEMainStateManager::Start, back from a Challenge Series race): Arcade Career races come back this way too, so backing out highlights Arcade Career
void __fastcall MainStateManager_AddChallengeReturnOption_Hook(FEStateManager* StateManager, void*, FEStateOption* StateOption)
{
	if (Active && StateOption) StateOption->Option = ARCADECAREER_MENU_OPTION;
	FEStateManager_AddStateOption(StateManager, StateOption);
}

// Year 1/2 sub menu (FeMainMenu_Sub.fng) before the Challenge Series list. Back goes list -> Year menu -> main menu.
static bool IsYearUnlocked(int EventYear) { return EventYear == 0 || UnlockAllThings || ACYear2Unlocked || IsYearComplete(EventYear - 1); }

// Year options: a locked year still reports the accept button, so selecting it can show why it's locked
static void* YearOptionVTable[FEICONOPTION_VTABLE_SLOTS];

static void __fastcall YearOption_React(BYTE* Option, void*, const char* Package, unsigned int Message, void* Object, unsigned int Param1, unsigned int Param2)
{
	if (Message == FEMESSAGE_ACCEPT && !Option[ICONOPTION_ENABLED])
	{
		FEStateManager_OnOptionSelected(*(FEStateManager**)_FEManager_mInstance, *(unsigned int*)(Option + ICONOPTION_ID), PAD_BUTTON_PRESSED);
		return;
	}
	((void(__thiscall*)(BYTE*, const char*, unsigned int, void*, unsigned int, unsigned int))((void**)_FEIconOption_vtable)[FEICONOPTION_REACT])(Option, Package, Message, Object, Param1, Param2);
}

static void FeYearMenu_AddOptions(MenuScreen* Screen)
{
	if (!YearOptionVTable[0])
	{
		memcpy(YearOptionVTable, (void*)_FEIconOption_vtable, sizeof(YearOptionVTable));
		YearOptionVTable[FEICONOPTION_REACT] = (void*)YearOption_React;
	}

	for (int y = 0; y < ARCADECAREER_YEARS; y++)
	{
		void* Option = GameMalloc(0x98);
		if (!Option) continue;
		bool OptionEnabled = IsYearUnlocked(y);
		bool Arg4 = false;
		FEIconOption_Construct(Option, GetCustomStringHash(y == 0 ? "GVR_AC_YEAR_1" : "GVR_AC_YEAR_2"), y, &OptionEnabled, &Arg4);
		*(void***)Option = YearOptionVTable;
		IconScroller_AddOption(Screen, Option);
	}

	// Same steps as the game's FeMainMenu_Sub AddOptions functions after their options
	void** VTable = *(void***)Screen;
	((void(__thiscall*)(MenuScreen*))VTable[7])(Screen);
	((void(__thiscall*)(MenuScreen*, int))VTable[3])(Screen, FEngIsMouseActive(Screen->PackageFilename));
	FEngPrintf(Screen->PackageFilename, FEOBJECT_SUBMENU_TITLE, "*%s*", GetLocalizedString_Hook(GetCustomStringHash("GVR_ARCADE_CAREER")));
	((void(__thiscall*)(MenuScreen*))VTable[8])(Screen);
}

// 0x9D07D4 (FeMainMenu_Sub.fng screen factory): the Year sub menu while the Challenge Series state manager is in its Year state
void* __cdecl FeMainMenuSub_Factory_Hook(void* ConstructData)
{
	FEStateManager* FEManager = *(FEStateManager**)_FEManager_mInstance;
	if (!Active || !FEManager || !FEStateManager_IsGameMode(FEManager, ARCADECAREER_GAMEMODE_YEARS)) return hb_FeMainMenuSub_Factory.fun(ConstructData);

	MenuScreen* Screen = (MenuScreen*)GameMalloc(FEMAINMENUSUB_SIZE);
	if (!Screen) return nullptr;
	const int Width = 32;
	const float Spacing = 20.0f;
	IconScrollerMenu_Construct(Screen, ConstructData, &Width, &Spacing);
	Screen->vtable = (void*)_FeMainMenuSub_Mode2_vtable;
	FeYearMenu_AddOptions(Screen);
	return Screen;
}

// 0x8C54CC (FEChallengeStateManager vtable, Start): Arcade Career starts with the Year sub menu, or the list when it comes back after a race
void __fastcall ChallengeStateManager_Start_Hook(FEChallengeStateManager* StateManager)
{
	Hash ReturnEvent = *(Hash*)(*(BYTE**)_FEManager_mInstance + FEMANAGER_EVENTHASH);
	if (Active && !IsEventHash(ReturnEvent))
	{
		FEStateManager_Push(StateManager, (const char*)_FeMainMenuSubScreenName, ARCADECAREER_STATE_YEARS);
		return;
	}

	// [ArcadeCareer] Autosave: after an event that changed the progress, the game's autosave flow (FEMemcardStateManager mode 1, as FEManager::HandleAutosave).
	// GVR's Challenge flow only saves at the next race start (EAutoSave in GRaceStatus::SetRacing). Child flow done in state 7 pushes the list (HandleChildFlowDone 0x5A5D20).
	MemcardManager* Memcard = *(MemcardManager**)_MemcardManager_spInstance;
	if (Active && ACAutosave && ArcadeCareer::TakeAutosaveRequest() && Memcard && Memcard->mAutosaveOn)
	{
		if (FEStateManager* Autosave = FEMemcardStateManager_CreateInstance(StateManager, 1))
		{
			DebugLog("ArcadeCareer: autosave"); // TEMPORARY
			FEStateManager_PushChildManager(StateManager, Autosave, 7);
			return;
		}
	}

	hb_ChallengeStateManager_Start.fun(StateManager);
}

// 0x8C5500 (FEChallengeStateManager vtable, HandleIsGameMode): tells the FeMainMenu_Sub factory to build the Year sub menu
bool __fastcall ChallengeStateManager_HandleIsGameMode_Hook(FEChallengeStateManager* StateManager, void*, int Mode)
{
	if (Mode == ARCADECAREER_GAMEMODE_YEARS) return Active && StateManager->mCurState == ARCADECAREER_STATE_YEARS;
	return hb_ChallengeStateManager_HandleIsGameMode.fun(StateManager, Mode);
}

// 0x8C5524 (FEChallengeStateManager vtable, HandleOptionSelected): a year opens its list
void __fastcall ChallengeStateManager_HandleOptionSelected_Hook(FEChallengeStateManager* StateManager, void*, int Option, int Button)
{
	// CarSelection: an Arcade Career event opens the car select (it asks for the transmission too), its accept starts the race (HandleChildFlowDone)
	if (Active && ACCarSelection > 0 && StateManager->mCurState == 0 && Button == PAD_BUTTON_PRESSED && *(BYTE**)_FeChallengeSeries)
	{
		ArrayScroller* Scroller = (ArrayScroller*)(*(BYTE**)_FeChallengeSeries + sizeof(MenuScreen));
		ChallengeDatum* Datum = (ChallengeDatum*)Scroller->currentDatum;
		if (Datum && !Datum->locked && IsEventHash(Datum->m_eventHash))
		{
			ArcadeCareerEvent& Event = HashEvent(Datum->m_eventHash);
			void* Memory = BeginCarSelect(Event.Area) ? GameMalloc(FECARSELECTSTATEMANAGER_SIZE) : nullptr;
			if (Memory)
			{
				hb_ChallengeStateManager_HandleOptionSelected.fun(StateManager, Option, 0); // Its event, list position and solo flag, without the transmission dialog
				int EventType = 0;
				DALManager_GetInt((void*)_gTheDALManager, DAL_EVENT_TYPE, &EventType, (int)GetRealEventHash(Event), -1, -1);
				FEStateManager* CarSelect = FECarSelectStateManager_Construct(Memory, StateManager, CARSELECT_MODE_RACE, EventType);
				// Opens on Arcade Presets (List: the event area's cars), or on Stock in All mode before any preset is unlocked
				std::vector<std::string> Presets;
				GetUnlockedPresetCars(Presets);
				((DWORD*)CarSelect)[FECARSELECTSTATEMANAGER_FILTER] = CARSELECT_FILTER_GAMEMODES | (Presets.empty() ? CARSELECT_FILTER_STOCK : ARCADEPRESETS_FILTER);
				FEStateManager_SwitchChildManager(StateManager, CarSelect, ARCADECAREER_STATE_CARSELECT, 1); // The list leaves like quick race's options do, HandleChildFlowDone pushes it back
				return;
			}
			EndCarSelect();
		}
	}

	if (StateManager->mCurState == ARCADECAREER_STATE_YEARS)
	{
		if (Option < 0 || Option >= ARCADECAREER_YEARS) return;
		if (!IsYearUnlocked(Option))
		{
			FEStateManager_ShowDialog(StateManager, ARCADECAREER_STATE_YEARLOCKED);
			return;
		}
		if (Option != Year) StateManager->mStartDatumNum = -1; // Start at the top of the other year's list
		Year = Option;
		FEStateManager_Switch(StateManager, *(const char**)_ChallengeSeriesScreenName, 0, 1);
		return;
	}

	hb_ChallengeStateManager_HandleOptionSelected.fun(StateManager, Option, Button);
}

// 0x8C552C (FEChallengeStateManager vtable, HandlePadBack): the list goes back to the Year sub menu, the Year sub menu to the main menu
void __fastcall ChallengeStateManager_HandlePadBack_Hook(FEChallengeStateManager* StateManager)
{
	if (Active && StateManager->mCurState == 0)
	{
		FEStateManager_Switch(StateManager, (const char*)_FeMainMenuSubScreenName, ARCADECAREER_STATE_YEARS, 1);
		return;
	}
	if (StateManager->mCurState == ARCADECAREER_STATE_YEARS)
	{
		FEStateManager_ExitToParent(StateManager);
		return;
	}
	if (StateManager->mCurState == ARCADECAREER_STATE_YEARLOCKED)
	{
		FEStateManager_PopBack(StateManager, ARCADECAREER_STATE_YEARS);
		return;
	}

	hb_ChallengeStateManager_HandlePadBack.fun(StateManager);
}

// 0x8C55BC (FEChallengeStateManager vtable, HandleShowDialog): "Complete YEAR 1 to unlock this challenge." with an OK button
void __fastcall ChallengeStateManager_HandleShowDialog_Hook(FEChallengeStateManager* StateManager)
{
	if (StateManager->mCurState != ARCADECAREER_STATE_YEARLOCKED)
	{
		hb_ChallengeStateManager_HandleShowDialog.fun(StateManager);
		return;
	}

	// The game's challenge lock text names a medal and a series; the year fills the first, the second stays empty
	char Message[256];
	sprintf_s(Message, GetLocalizedString_Hook(LANGHASH_COMPLETE_TO_UNLOCK), GetLocalizedString_Hook(GetCustomStringHash("GVR_AC_YEAR_1")), "");
	for (char* Space; (Space = strstr(Message, "  ")) != nullptr;) memmove(Space, Space + 1, strlen(Space));
	FEDialogScreen_ShowOk(Message);
}

// 0x8C54D8 (FEChallengeStateManager vtable, HandleButtonPressed): OK closes the locked year dialog
void __fastcall ChallengeStateManager_HandleButtonPressed_Hook(FEChallengeStateManager* StateManager, void*, unsigned int Button)
{
	if (StateManager->mCurState == ARCADECAREER_STATE_YEARLOCKED)
	{
		FEStateManager_PopBack(StateManager, ARCADECAREER_STATE_YEARS);
		return;
	}
	hb_ChallengeStateManager_HandleButtonPressed.fun(StateManager, Button);
}

// 0x8C54E4 (FEChallengeStateManager vtable, HandleChildFlowDone): CarSelection's car select accepted starts the race, backing out pushes the list again
void __fastcall ChallengeStateManager_HandleChildFlowDone_Hook(FEChallengeStateManager* StateManager, void*, int ExitPoint)
{
	if (StateManager->mCurState != ARCADECAREER_STATE_CARSELECT)
	{
		hb_ChallengeStateManager_HandleChildFlowDone.fun(StateManager, ExitPoint);
		return;
	}

	if (ExitPoint == CARSELECT_EXIT_ACCEPTED)
	{
		FEStateManager_ChangeState(StateManager, FECHALLENGESTATE_STARTRACE); // As after the transmission dialog
		return;
	}
	EndCarSelect();
	FEStateManager_Push(StateManager, *(const char**)_ChallengeSeriesScreenName, 0); // The list left for the car select (SwitchChildManager), it comes back on its event (mStartDatumNum)
}

// 0x5A5CCD (FEChallengeStateManager::HandleStateChange)
void __cdecl ChallengeStateManager_StartRace_Hook(Hash EventHash, int EntryPoint)
{
	RestoreRules();
	RaceEvent = -1;

	if (IsEventHash(EventHash))
	{
		ArcadeCareerEvent& Event = HashEvent(EventHash);
		Hash RealHash = GetRealEventHash(Event);
		if (!GRaceDatabase_GetRaceFromHash(*(void**)_GRaceDatabase, RealHash)) return; // Missing race, stay in the list

		RaceYear = HashYear(EventHash);
		RaceEvent = EventHash & 0xFF;
		ApplyRaceRules(RaceYear, RaceEvent);
		if (GetCarSelectMode()) TakePickedCar();
		else
		{
			RaceCarKey.clear();
			PickRaceCar(RaceEvent);
		}
		hb_ChallengeStateManager_StartRace.fun(RealHash, EntryPoint);
		return;
	}

	hb_ChallengeStateManager_StartRace.fun(EventHash, EntryPoint);
}

// 0x736EC3 (track streamer unload): GVR keeps the race hash of its last section preload, so free roam after an Arcade Career race was saved into that race's
// PreloadSections.bin entry (CE.15.2 grew from 41 to 125 sections) and the next race preloaded free roam sections instead of its road (cars fell through).
// Save only while GVR's race name is the one the list was preloaded for.
void __fastcall GvrSectionList_Update_Hook(void* SectionList)
{
	const char* RaceName = GVR_GetRaceName();
	Hash ListHash = *(Hash*)((BYTE*)SectionList + GVRSECTIONLIST_RACEHASH);
	if (!RaceName || bStringHash(RaceName) != ListHash)
	{
		DebugLog("ArcadeCareer: PreloadSections.bin not updated, race %s, list %08X", RaceName ? RaceName : "none", ListHash); // TEMPORARY
		return;
	}
	GvrSectionList_Update(SectionList);
}

// 0x5F3ACB: after GVR's checkpoint setup for the race
int __cdecl GvrCheckpoints_SetupTrack_Hook()
{
	// Every race takes its banner model from its own track, as on a fresh boot
	*(void**)_GvrBannerModel = nullptr;
	*(int*)_GvrBannerAnim = 0;
	int Result = hb_GvrCheckpoints_SetupTrack.fun();
	OnCheckpointsSetup();
	return Result;
}

// 0x8B16F4 (DALChallenge vtable, GetInt)
bool __fastcall DALChallenge_GetInt_Hook(void* DAL, void*, int ValueID, int* Value, int Arg1, int Arg2, int Arg3)
{
	if (Active && ValueID == DAL_CHALLENGE_SERIES_EVENT_COUNT) // Event count
	{
		*Value = ARCADECAREER_EVENTS;
		return true;
	}
	if (Active && ValueID == DAL_CHALLENGE_EVENT_HASH_BY_INDEX) // Event hash by index
	{
		if (Arg1 < 0 || Arg1 >= ARCADECAREER_EVENTS) return false;
		*Value = MakeEventHash(Year, Arg1);
		return true;
	}
	if (ValueID == DAL_CHALLENGE_CAR_NAME_HASH && IsEventHash(Arg1)) // Car name: the car type with EventCars (the car is random), else the race's player car (preset ride or car type), else the car type
	{
		*Value = 0;
		if (!ACEventCars && hb_DALChallenge_GetInt.fun(DAL, ValueID, Value, GetRealEventHash(HashEvent(Arg1)), Arg2, Arg3) && *Value) return true;
		return GetEventInt(Arg1, ValueID, Value);
	}
	if (ValueID != DAL_CHALLENGE_JUST_GOT_BUSTED && IsEventHash(Arg1)) return GetEventInt(Arg1, ValueID, Value);

	return hb_DALChallenge_GetInt.fun(DAL, ValueID, Value, Arg1, Arg2, Arg3);
}

// 0x8B16E4 (DALChallenge vtable, GetFloat)
bool __fastcall DALChallenge_GetFloat_Hook(void* DAL, void*, int ValueID, float* Value, int Arg1, int Arg2, int Arg3)
{
	if (IsEventHash(Arg1))
	{
		*Value = ValueID == DAL_CHALLENGE_16022 ? (float)HashEvent(Arg1).Target : 0.0f; // Goal
		return true;
	}

	return hb_DALChallenge_GetFloat.fun(DAL, ValueID, Value, Arg1, Arg2, Arg3);
}

// 0x8B1704 (DALChallenge vtable, GetString): medal names for the locked text, rewards
bool __fastcall DALChallenge_GetString_Hook(void* DAL, void*, int ValueID, char* Buffer, int BufferSize, int Arg1, int Arg2, int Arg3)
{
	if (Active || IsEventHash(Arg1))
	{
		if (Buffer && BufferSize > 0) Buffer[0] = 0;
		return true;
	}

	return hb_DALChallenge_GetString.fun(DAL, ValueID, Buffer, BufferSize, Arg1, Arg2, Arg3);
}

enum : DWORD { ASM_72CDA9 = ADDR(0x72CDA9) };
// 0x72CD19 (SoundAI update): the player got a wingman whose crew member has no voice, so the wingman sound lookup (sub_71BB10) gives null; skip it instead of calling through null
void __declspec(naked) SoundAI_WingmanNullCheckCodeCave()
{
	_asm
	{
		test eax, eax
		jz caveexit
		mov edx, dword ptr[eax]
		push 1
		mov ecx, eax
		call dword ptr[edx + 0x4C]

		caveexit :
		push ASM_72CDA9
		retn
	}
}
