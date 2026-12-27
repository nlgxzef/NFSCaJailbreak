#pragma once

#include "InGameFunctions.h"
#include "UserProfile.h"
#include "ArcadeCareer.h"
#include "ScreenPrintf.h"
#include "Defines.h"
#include "FEColor.h"
#include "FEObject.h"
#include "FeControllerConfig.h"
#include "IMemcardSavable.h"

// The profile's key and button bindings, and the controller options' list of them (FeControllerConfig).
// The game lists and saves 20 of the 29 actions with a name, all 29 only for one wheel (Logitech G25). Its profile data always has 29 for controllers, but only for the connected ones.
// So every binding goes in Controls.ini next to the profile (like ArcadeCareer.ini), which wins over the profile's. The game still saves its own as before, for playing without the mod.
// [Keyboard] or [<controller's name>]
// It also has the game's other controls that aren't in the list (menus, skipping cutscenes, debug cameras), with the game's names.
// GAME_ACTION_NOS = Left Alt, N   (one or two keys or buttons; empty: none)
#define CONTROLSFILE_NAME "Controls.ini"
#define CONTROLSFILE_KEYBOARD "Keyboard"

struct SpeedScript;
struct PCControllerSettings : IMemcardSavable {};

#define NUM_SAVED_KEYBOARD_ACTIONS 20

// int __stdcall (eInputDeviceType DeviceType, int Joystick): FeControllerConfigScreenHelper's action count. Joystick -1 = any
#define _GetNumListedActions ADDR(0x63A4A0) // PC: 0x6924F0
inline const GameAddress GetNumListedActions_Calls[] = // Every call but the ones that save and load (0x477820, 0x4874F0)
{
	0x529584, 0x529594, 0x5295BF, 0x52962F, 0x529658, 0x5296D6, // The options menu's copy, to see what changed
	0x529755, 0x5297D4, 0x5297FC, 0x529886,
	0x536A97, 0x536B30, 0x536B83, 0x536C36, 0x536C7F, 0x536CFB, 0x5693B1, 0x56952B, // FeControllerConfig, with room for 29
};
inline injector::hook_back<int(__stdcall*)(int DeviceType, int Joystick)> hb_GetNumListedActions;
int __stdcall GetNumListedActions_Hook(int DeviceType, int Joystick);

#define PCCONTROLLERSETTINGS_VTABLE_SAVEDATA ADDR(0x8B1A90) // 0x477820
#define PCCONTROLLERSETTINGS_VTABLE_LOADDATA ADDR(0x8B1A94) // 0x4874F0

inline char* (__thiscall* hb_PCControllerSettings_SaveData)(PCControllerSettings* Settings, char* Buffer, char* EndOfBuffer) = nullptr;
char* __fastcall PCControllerSettings_SaveData_Hook(PCControllerSettings* Settings, void*, char* Buffer, char* EndOfBuffer);
inline void(__thiscall* hb_PCControllerSettings_LoadData)(PCControllerSettings* Settings, SpeedScript* Script) = nullptr;
void __fastcall PCControllerSettings_LoadData_Hook(PCControllerSettings* Settings, void*, SpeedScript* Script);

// --- The keyboard's Pause row: shown with its key (Esc), grayed out. Esc also cancels assigning, so it can't be changed or cleared there. Controllers' buttons can.
struct ControlDatum : ArrayDatum // One of the two keys of a row
{
	char KeyText[260];
	Hash ActionText; // 0x62AF00
};

struct ControlSlot // vtable 0x8BD0E0
{
	void* vtable;
	BYTE Node[8]; // bTNode<ArraySlot>
	FEObject* KeyBox;
	void* scripts; // ArrayScripts*
	FEObject* ActionText; // Both slots of a row have it
	FEObject* KeyText;
};

static_assert(offsetof(ControlDatum, KeyText) == 24);
static_assert(offsetof(ControlDatum, ActionText) == 284);
static_assert(offsetof(ControlSlot, KeyText) == 24);

#define CONTROLS_LOCKED_GRAY 110 // r, g and b of a grayed out row's texts

inline Hash(__cdecl* GetActionNameHash)(int Action) = (Hash(__cdecl*)(int))ADDR(0x62AF00);

#define CONTROLSLOT_VTABLE_UPDATE ADDR(0x8BD0E4) // 0x546250
inline void(__thiscall* hb_ControlSlot_Update)(ControlSlot* Slot, ControlDatum* Datum, bool IsSelected, FEObject* Cursor) = nullptr;
void __fastcall ControlSlot_Update_Hook(ControlSlot* Slot, void*, ControlDatum* Datum, bool IsSelected, FEObject* Cursor);

#define GETBINDINGTEXT_CALL ADDR(0x62B536)
inline injector::hook_back<void(__cdecl*)(char* Text, size_t Size, int DeviceType, const int* Binding)> hb_GetBindingText; // 0x62B2E0
void __cdecl GetBindingText_Hook(char* Text, size_t Size, int DeviceType, const int* Binding);

void DeleteControlsFile(); // The current profile's
void SaveControlsToIni_Install();

extern FeControllerConfig* ControlsScreen;

extern std::map<FEObject*, FEColor> GrayedTexts;

bool IsLockedControl(const FeControllerConfig* Screen, const ArrayDatum* Datum);

extern bool IsSavePending;

std::filesystem::path GetControlsFilePath();

std::string GetDeviceSection(int Joystick);

int* GetBinding(int Action, int Joystick, int Slot);

std::string GetBindingName(int Type, int Code);

bool IsFileAction(int Action);

std::string Trim(const std::string& Text);
// --- Controls.ini, as lines: comments, unknown keys and the sections of controllers that aren't connected stay as they are
struct ControlsFile
{
	std::vector<std::string> Lines;

	static bool IsSection(const std::string& Line, std::string* Name = nullptr)
	{
		std::string Text = Trim(Line);
		size_t End = Text.rfind(']'); // A controller's name can have brackets
		if (Text.empty() || Text[0] != '[' || End == std::string::npos) return false;
		if (Name) *Name = Trim(Text.substr(1, End - 1));
		return true;
	}

	static bool IsKey(const std::string& Line, const char* Key)
	{
		size_t Equals = Line.find('=');
		return Equals != std::string::npos && !_stricmp(Trim(Line.substr(0, Equals)).c_str(), Key);
	}

	static std::string GetLineValue(const std::string& Line)
	{
		std::string Value = Line.substr(Line.find('=') + 1);
		Value = Value.substr(0, Value.find(';'));
		return Trim(Value.substr(0, Value.find("//")));
	}

	int FindSection(const std::string& Name) const
	{
		std::string Section;
		for (size_t i = 0; i < Lines.size(); i++) if (IsSection(Lines[i], &Section) && !_stricmp(Section.c_str(), Name.c_str())) return (int)i;
		return -1;
	}

	int FindKey(int Section, const char* Key) const
	{
		for (size_t i = Section + 1; i < Lines.size() && !IsSection(Lines[i]); i++) if (IsKey(Lines[i], Key)) return (int)i;
		return -1;
	}

	void Set(const std::string& Name, const char* Key, const std::string& Value)
	{
		int Section = FindSection(Name);
		if (Section < 0)
		{
			if (!Lines.empty() && !Trim(Lines.back()).empty()) Lines.push_back("");
			Section = (int)Lines.size();
			Lines.push_back("[" + Name + "]");
		}
		std::string Line = Trim(std::string(Key) + " = " + Value);
		int Found = FindKey(Section, Key);
		if (Found >= 0)
		{
			if (_stricmp(GetLineValue(Lines[Found]).c_str(), Value.c_str())) Lines[Found] = Line;
			return;
		}
		size_t End = Section + 1;
		while (End < Lines.size() && !IsSection(Lines[End])) End++;
		while (End > (size_t)Section + 1 && Trim(Lines[End - 1]).empty()) End--;
		Lines.insert(Lines.begin() + End, Line);
	}

	bool Read(const std::filesystem::path& Path)
	{
		std::ifstream File(Path);
		if (!File) return false;
		for (std::string Line; std::getline(File, Line);) Lines.push_back(Line);
		return !File.bad();
	}
};
