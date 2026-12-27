#include "stdafx.h"
#include "MemcardManager.h"
#include "ArcadeCareer.h"
#include "PCControllerSettings.h"
#include "DebugLog.h"
#include "FEObject.h"
#include "FEBootFlowStateManager.h"
#include "ArcadePresets.h"
#include "CustomStrings.h"
#include "UserProfile.h"
#include "Settings.h"
#include "GameDevice.h"
#include "HookReferences.h"
#include "ResourceFiles.h"
#include "Languages.h"
#include "PresetCar.h"
#include "GlobalVariables.h"
#include "InGameFunctions.h"
#include "FEngine.h"
#include "cFEng.h"

static bool IsWrittenAction(int Action)
{
	switch (Action)
	{
	case ACTION_SC_W: case ACTION_SC_A: case ACTION_SC_S: case ACTION_SC_D: case ACTION_SC_NUMPAD5:
	case ACTION_DEBUG_ACTION_TOGGLECAM: case ACTION_DEBUG_ACTION_TOGGLECARCOLOR:
		return false; // They don't do anything
	}
	return IsFileAction(Action);
}

static std::string GetBindingsValue(int Action, int Joystick)
{
	std::string Names[2];
	for (int Slot = 0; Slot < 2; Slot++)
	{
		int* Binding = GetBinding(Action, Joystick, Slot);
		Names[Slot] = GetBindingName(Binding[0], Binding[Joystick < 0 ? 1 : 2]);
	}
	return Names[1].empty() ? Names[0] : Names[0] + ", " + Names[1];
}

// Written to a temporary file next to it, which then replaces it, so a crash while saving can't leave it half written
static void SaveControlsFile()
{
	std::filesystem::path Path = GetControlsFilePath();
	std::error_code Error;
	if (Path.empty() || !std::filesystem::exists(Path.parent_path(), Error)) return;

	ControlsFile File;
	if (std::filesystem::exists(Path, Error))
	{
		if (!File.Read(Path))
		{
			DebugLog("Controls: can't read %s, not saved", Path.string().c_str());
			return;
		}
	}
	else
	{
		File.Lines = {
			"; NFSCaJailbreak controls of this profile. Edit them while the game isn't running.",
			"; ACTION = key or button, second key or button. Nothing after the = : none.",
			"; Keys have their names on a US keyboard. Controllers: Button 1, POV Up, Axis X-, Rotation X+, Slider 1-" };
	}

	for (int Joystick = -1; Joystick < *(int*)_NumJoysticks; Joystick++)
	{
		std::string Name = GetDeviceSection(Joystick);
		if (Name.empty()) continue;
		for (int Action = 0; Action < NUM_ACTIONS; Action++)
		{
			if (IsWrittenAction(Action)) File.Set(Name, ((DefaultActionBinding*)_DefaultActionBindings)[Action].ActionName, GetBindingsValue(Action, Joystick));
		}
	}

	std::filesystem::path TempPath = Path;
	TempPath += ".tmp";
	{
		std::ofstream Out(TempPath, std::ios::trunc);
		for (auto& Line : File.Lines) Out << Line << "\n";
		Out.close();
		if (!Out)
		{
			DebugLog("Controls: can't write %s", TempPath.string().c_str());
			return;
		}
	}
	std::filesystem::rename(TempPath, Path, Error);
	DebugLog("Controls: saved %s%s", Path.string().c_str(), Error ? (" failed: " + Error.message()).c_str() : "");
}

// 0x53F1B1, 0x53F20D, 0x53F29D, 0x53F34D (binary savable helper constructors, call MemcardManager::AddBinarySavable)
// Helpers keep their name hash at +0x0C, but MemcardManager saves and matches binary blocks by +0x10, which nothing sets (same on PC).
// The helpers come from malloc, so the key is random every run: saved blocks don't match on load, get skipped by their declared size,
// the reader runs into garbage and crashes in the decompressor (the game then quits right after "Load complete").
void MemcardManager_AddBinarySavable_Hook(DWORD* BinarySavable)
{
	BinarySavable[4] = BinarySavable[3];
	hb_MemcardManager_AddBinarySavable.fun(BinarySavable);
}

std::filesystem::path GetSaveFolder()
{
	char Documents[MAX_PATH] = {};
	auto GameSHGetFolderPathA = *(decltype(&SHGetFolderPathA)*)ADDR(0x8A83E8); // The game's import, so CustomUserFilesDirectoryInGameDir applies
	if (FAILED(GameSHGetFolderPathA(nullptr, CSIDL_PERSONAL, nullptr, 0, Documents))) return {};
	return std::filesystem::path(Documents) / SaveFolderName;
}

std::filesystem::path GetProfileFolder()
{
	BYTE* Manager = *(BYTE**)_MemcardManager_spInstance;
	const char* EntryName = Manager ? *(const char**)(Manager + MEMCARDMANAGER_ENTRYNAME) : nullptr;
	std::filesystem::path Folder = GetSaveFolder();
	if (!EntryName || !EntryName[0] || Folder.empty()) return {};
	return Folder / EntryName;
}

// 0x52BD20 (MemcardManager::Delete, vtable slots): the game's delete removes the profile's files and folder; the Arcade Career progress file
// (ArcadeCareer.ini) and the controls (Controls.ini) in the folder aren't among them, so they go first or the folder stays
void __fastcall MemcardManager_Delete_Hook(void* Manager)
{
	const char* EntryName = *(const char**)((BYTE*)Manager + MEMCARDMANAGER_ENTRYNAME);
	DebugLog("MemcardManager::Delete: %s", EntryName ? EntryName : "(null)");
	if (EntryName && EntryName[0]) {
		ArcadeCareer::DeleteCompletion(EntryName);
		DeleteControlsFile();
	}
	MemcardManager_Delete(Manager);
}

// --- Save icon ([HUD] AutosaveIconDuration) ---

AutosaveIconState IconState = AUTOSAVEICON_NONE;
DWORD IconShownTime = 0, IconLeaveTime = 0;
bool IconEventsToFix = false;

static bool HasObjectWithGUID(FEMinList& Objects, unsigned int GUID)
{
	FELIST_FOR(Objects, FEObject, Object)
		if (Object->GUID == GUID || (Object->Type == FE_Group && HasObjectWithGUID(((FEGroup*)Object)->Children, GUID))) return true;
	return false;
}

// The icon's APPEAR and LEAVE scripts send events with the same names to an object the package doesn't have, and the game then sends them to every package.
// The HUD's BUSTED_EVADE_GROUP and COOLDOWN play their own APPEAR and LEAVE for them, so the pursuit board lost its BUSTED and EVADE texts until the HUD was set up again.
// The game's own saves finish before APPEAR gets that far.
static void RemoveStrayEvents(FEPackage* Package, FEMinList& Objects)
{
	FELIST_FOR(Objects, FEObject, Object)
	{
		FELIST_FOR(Object->Scripts, FEScript, Script)
			for (int i = 0; i < Script->Events.Count; i++)
			{
				FEEvent& Event = Script->Events.pEvent[i];
				if (Event.Target && Event.Target < 0xFFFFFFFA && Event.EventID && !HasObjectWithGUID(Package->Objects, Event.Target))
				{
					DebugLog("AutosaveIcon: event %08X of script %08X has no target, removed", Event.EventID, Script->ID);
					Event.EventID = 0; // Nothing answers message 0
				}
			}
		if (Object->Type == FE_Group) RemoveStrayEvents(Package, ((FEGroup*)Object)->Children);
	}
}

// MemcardManager vtable slots, every frame. OnSaveDone comes from here too, so the package is unloaded where the game does it.
void __fastcall MemcardManager_Update_Hook(MemcardManager* Manager, void*, int Arg)
{
	MemcardManager_Update(Manager, Arg);

	if (IconEventsToFix) // The package can load a little after the push
	{
		FEPackage* Package = (FEPackage*)FEngFindPackage(AUTOSAVE_OVERLAY_PACKAGE);
		if (Package)
		{
			RemoveStrayEvents(Package, Package->Objects);
			IconEventsToFix = false;
		}
	}
	if (IconState == AUTOSAVEICON_NONE) return;

	void** FEng = *(void***)_FEngManager; // cFEng: FEngine* at +0
	if (!FEng || !cFEng_IsPackagePushed(FEng, AUTOSAVE_OVERLAY_PACKAGE)) // Already hidden with an error, a dialog or the pause menu
	{
		IconState = AUTOSAVEICON_NONE;
		return;
	}

	DWORD Now = GetTickCount();
	if (IconState == AUTOSAVEICON_WAITING && Now - IconShownTime >= (DWORD)(AutosaveIconDuration * 1000.0f))
	{
		FEngQueuePackageMessage(FEng, AUTOSAVE_OVERLAY_LEAVE, AUTOSAVE_OVERLAY_PACKAGE, 0);
		IconState = AUTOSAVEICON_LEAVING;
		IconLeaveTime = Now;
	}
	else if (IconState == AUTOSAVEICON_LEAVING && Now - IconLeaveTime >= AUTOSAVE_OVERLAY_LEAVE_TIME)
	{
		FEngine_UnloadPackage(FEng[0], FEngFindPackage(AUTOSAVE_OVERLAY_PACKAGE));
		IconState = AUTOSAVEICON_NONE;
		DebugLog("AutosaveIcon: hidden after %u ms", Now - IconShownTime);
	}
}

// 0x8C00B4, 0x8E82FC (MemcardManager vtables, InitSaveData): the profile is saved with the first stock car in place of an Arcade Presets car
// (quick race car, the quick race settings' cars...), so it never refers to cars that aren't there without this feature
int __fastcall MemcardManager_InitSaveData_Hook(void* Manager, void*, int SaveType)
{
	UserProfile* Profile = GetUserProfile(0);
	if (!Profile || !ArcadePresets::NumRecords) return MemcardManager_InitSaveData(Manager, SaveType);

	std::unordered_map<unsigned int, int> Handles;
	for (int i = 0; i < ArcadePresets::NumRecords; i++) Handles[ArcadePresets::Records[i].Handle] = i;

	unsigned int Fallback = ArcadePresets::GetFallbackHandle(&Profile->mCarStable);
	std::vector<std::pair<unsigned int*, unsigned int>> Replaced;
	BYTE* Start = (BYTE*)Profile;
	BYTE* StableStart = (BYTE*)&Profile->mCarStable;
	BYTE* StableEnd = StableStart + sizeof(FEPlayerCarDB);
	for (BYTE* Field = Start; Field + 4 <= Start + USERPROFILE_SIZE; Field += 4)
	{
		if (Field >= StableStart && Field < StableEnd) continue;
		unsigned int* Value = (unsigned int*)Field;
		if (Handles.count(*Value))
		{
			Replaced.push_back({ Value, *Value });
			*Value = Fallback;
		}
	}
	if (!Replaced.empty()) DebugLog("ArcadePresets: saving the profile with car %08X in place of %d Arcade Presets car references", Fallback, (int)Replaced.size());

	int Result = MemcardManager_InitSaveData(Manager, SaveType);
	for (auto& Field : Replaced) *Field.first = Field.second;
	return Result;
}

int __fastcall MemcardManager_SaveDone_Hook(void* Manager, void*, int Result)
{
	if (IsSavePending && *(int*)((BYTE*)Manager + MEMCARDMANAGER_SAVETYPE) == 0) SaveControlsFile();
	IsSavePending = false;
	return hb_MemcardManager_SaveDone(Manager, Result);
}

// 0x537CFD: the arcade only has memcard/LOCALE_ENGLISH.loc. A missing file leaves the memcard message table unread, which crashes the first memcard message.
const char* __cdecl MemcardManager_GetLanguageName_Hook(int Language)
{
	return GetMemcardLanguageName(Language);
}
