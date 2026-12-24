#include "stdafx.h"
#include "PCControllerSettings.h"
#include "GameDevice.h"
#include "MemcardManager.h"
#include "HookReferences.h"
#include "DebugLog.h"
#include "FeControllerConfig.h"
#include <array>

int __stdcall GetNumListedActions_Hook(int, int)
{
	return NUM_LISTED_ACTIONS;
}

// --- Names of keys and buttons
struct KeyName { int Key; const char* Name; };
static const KeyName KeyNames[] = // DirectInput key codes are places on the keyboard, the names are the US layout's
{
	{ DIK_ESCAPE, "Esc" }, { DIK_1, "1" }, { DIK_2, "2" }, { DIK_3, "3" }, { DIK_4, "4" }, { DIK_5, "5" }, { DIK_6, "6" }, { DIK_7, "7" }, { DIK_8, "8" }, { DIK_9, "9" }, { DIK_0, "0" },
	{ DIK_MINUS, "Minus" }, { DIK_EQUALS, "Equals" }, { DIK_BACK, "Backspace" }, { DIK_TAB, "Tab" },
	{ DIK_Q, "Q" }, { DIK_W, "W" }, { DIK_E, "E" }, { DIK_R, "R" }, { DIK_T, "T" }, { DIK_Y, "Y" }, { DIK_U, "U" }, { DIK_I, "I" }, { DIK_O, "O" }, { DIK_P, "P" },
	{ DIK_LBRACKET, "Left Bracket" }, { DIK_RBRACKET, "Right Bracket" }, { DIK_RETURN, "Enter" }, { DIK_LCONTROL, "Left Ctrl" },
	{ DIK_A, "A" }, { DIK_S, "S" }, { DIK_D, "D" }, { DIK_F, "F" }, { DIK_G, "G" }, { DIK_H, "H" }, { DIK_J, "J" }, { DIK_K, "K" }, { DIK_L, "L" },
	{ DIK_SEMICOLON, "Semicolon" }, { DIK_APOSTROPHE, "Apostrophe" }, { DIK_GRAVE, "Grave" }, { DIK_LSHIFT, "Left Shift" }, { DIK_BACKSLASH, "Backslash" },
	{ DIK_Z, "Z" }, { DIK_X, "X" }, { DIK_C, "C" }, { DIK_V, "V" }, { DIK_B, "B" }, { DIK_N, "N" }, { DIK_M, "M" },
	{ DIK_COMMA, "Comma" }, { DIK_PERIOD, "Period" }, { DIK_SLASH, "Slash" }, { DIK_RSHIFT, "Right Shift" }, { DIK_MULTIPLY, "Numpad Multiply" },
	{ DIK_LMENU, "Left Alt" }, { DIK_SPACE, "Space" }, { DIK_CAPITAL, "Caps Lock" },
	{ DIK_F1, "F1" }, { DIK_F2, "F2" }, { DIK_F3, "F3" }, { DIK_F4, "F4" }, { DIK_F5, "F5" }, { DIK_F6, "F6" }, { DIK_F7, "F7" }, { DIK_F8, "F8" }, { DIK_F9, "F9" }, { DIK_F10, "F10" },
	{ DIK_F11, "F11" }, { DIK_F12, "F12" }, { DIK_F13, "F13" }, { DIK_F14, "F14" }, { DIK_F15, "F15" },
	{ DIK_NUMLOCK, "Num Lock" }, { DIK_SCROLL, "Scroll Lock" },
	{ DIK_NUMPAD7, "Numpad 7" }, { DIK_NUMPAD8, "Numpad 8" }, { DIK_NUMPAD9, "Numpad 9" }, { DIK_SUBTRACT, "Numpad Minus" },
	{ DIK_NUMPAD4, "Numpad 4" }, { DIK_NUMPAD5, "Numpad 5" }, { DIK_NUMPAD6, "Numpad 6" }, { DIK_ADD, "Numpad Plus" },
	{ DIK_NUMPAD1, "Numpad 1" }, { DIK_NUMPAD2, "Numpad 2" }, { DIK_NUMPAD3, "Numpad 3" }, { DIK_NUMPAD0, "Numpad 0" }, { DIK_DECIMAL, "Numpad Period" },
	{ DIK_OEM_102, "OEM 102" }, { DIK_NUMPADENTER, "Numpad Enter" }, { DIK_RCONTROL, "Right Ctrl" }, { DIK_DIVIDE, "Numpad Divide" }, { DIK_SYSRQ, "Print Screen" }, { DIK_RMENU, "Right Alt" },
	{ DIK_PAUSE, "Pause" }, { DIK_HOME, "Home" }, { DIK_UP, "Up" }, { DIK_PRIOR, "Page Up" }, { DIK_LEFT, "Left" }, { DIK_RIGHT, "Right" }, { DIK_END, "End" }, { DIK_DOWN, "Down" },
	{ DIK_NEXT, "Page Down" }, { DIK_INSERT, "Insert" }, { DIK_DELETE, "Delete" }, { DIK_LWIN, "Left Win" }, { DIK_RWIN, "Right Win" }, { DIK_APPS, "Menu" },
};

static std::string GetKeyName(int Key)
{
	for (auto& Name : KeyNames) if (Name.Key == Key) return Name.Name;
	return "Key " + std::to_string(Key);
}

static int GetNumBindingCodes(int Type)
{
	switch (Type)
	{
	case BINDING_KEY: return 256;
	case BINDING_BUTTON: return _countof(JoystickState::Buttons);
	case BINDING_POV: return 4;
	case BINDING_AXIS_LOW: case BINDING_AXIS_HIGH: return _countof(JoystickState::Axes);
	case BINDING_ROTATION_LOW: case BINDING_ROTATION_HIGH: return _countof(JoystickState::Rotation);
	case BINDING_SLIDER_LOW: case BINDING_SLIDER_HIGH: return _countof(JoystickState::Sliders);
	}
	return 0;
}

std::string GetBindingName(int Type, int Code)
{
	static const char* const Directions[] = { "Up", "Right", "Down", "Left" };
	static const char* const Axes[] = { "X", "Y", "Z" };
	if (Code < 0 || Code >= GetNumBindingCodes(Type)) return {};
	switch (Type)
	{
	case BINDING_KEY: return GetKeyName(Code);
	case BINDING_BUTTON: return "Button " + std::to_string(Code + 1); // Like in the controller options
	case BINDING_POV: return std::string("POV ") + Directions[Code];
	case BINDING_AXIS_LOW: return std::string("Axis ") + Axes[Code] + "-";
	case BINDING_AXIS_HIGH: return std::string("Axis ") + Axes[Code] + "+";
	case BINDING_ROTATION_LOW: return std::string("Rotation ") + Axes[Code] + "-";
	case BINDING_ROTATION_HIGH: return std::string("Rotation ") + Axes[Code] + "+";
	case BINDING_SLIDER_LOW: return "Slider " + std::to_string(Code + 1) + "-";
	case BINDING_SLIDER_HIGH: return "Slider " + std::to_string(Code + 1) + "+";
	}
	return {};
}

std::string Trim(const std::string& Text)
{
	size_t Start = Text.find_first_not_of(" \t\r");
	return Start == std::string::npos ? std::string() : Text.substr(Start, Text.find_last_not_of(" \t\r") - Start + 1);
}

// --- Bindings of a device. Joystick -1: the keyboard
int* GetBinding(int Action, int Joystick, int Slot) { return ((ActionBinding*)_ActionBindings)[Action].Bindings[2 * Joystick + 2 + Slot]; }


// False if it's not the name of a key (or a button, for controllers)
static bool ParseBinding(const std::string& Name, int Joystick, int(&Binding)[3])
{
	memset(Binding, 0, sizeof(Binding));
	if (Name.empty()) return true;
	for (int Type = Joystick < 0 ? BINDING_KEY : BINDING_BUTTON; Type <= (Joystick < 0 ? BINDING_KEY : BINDING_SLIDER_HIGH); Type++)
	{
		for (int Code = 0; Code < GetNumBindingCodes(Type); Code++)
		{
			if (_stricmp(GetBindingName(Type, Code).c_str(), Name.c_str())) continue;
			Binding[0] = Type;
			Binding[1] = Joystick < 0 ? Code : Joystick;
			Binding[2] = Joystick < 0 ? 0 : Code;
			return true;
		}
	}
	return false;
}

static bool SetBindingsValue(int Action, int Joystick, const std::string& Value)
{
	size_t Comma = Value.find(',');
	int Bindings[2][3];
	if (!ParseBinding(Trim(Value.substr(0, Comma)), Joystick, Bindings[0])) return false;
	if (!ParseBinding(Comma == std::string::npos ? std::string() : Trim(Value.substr(Comma + 1)), Joystick, Bindings[1])) return false;
	for (int Slot = 0; Slot < 2; Slot++) memcpy(GetBinding(Action, Joystick, Slot), Bindings[Slot], sizeof(Bindings[Slot]));
	return true;
}

std::string GetDeviceSection(int Joystick)
{
	if (Joystick < 0) return CONTROLSFILE_KEYBOARD;
	InputDevice* Device = GetJoystickDevice(Joystick);
	return Device ? Trim(std::string(Device->Name, strnlen(Device->Name, sizeof(Device->Name)))) : std::string();
}


// The actions of the file: the listed ones and the rest of the game's
bool IsFileAction(int Action) { return Action != ACTION_HUDACTION_NEXTSONG; } // Follows "Play Next Song" of the list (UpdateNextSongBindings)


// The bindings of the actions that aren't in the list, from before any profile was loaded: only the file changes them, so the last profile's would stay
static void ResetOtherBindings()
{
	static std::vector<std::array<int, 3>> Defaults;
	static int NumSlots = 0;
	bool IsFirst = Defaults.empty();
	if (IsFirst)
	{
		NumSlots = 2 + 2 * *(int*)_NumJoysticks;
		Defaults.resize((NUM_ACTIONS - NUM_LISTED_ACTIONS) * NumSlots);
	}
	for (int Action = NUM_LISTED_ACTIONS; Action < NUM_ACTIONS; Action++)
	{
		int* Bindings = ((ActionBinding*)_ActionBindings)[Action].Bindings[0];
		int* Default = Defaults[(Action - NUM_LISTED_ACTIONS) * NumSlots].data();
		if (IsFirst) memcpy(Default, Bindings, NumSlots * sizeof(int[3]));
		else memcpy(Bindings, Default, NumSlots * sizeof(int[3]));
	}
}

std::filesystem::path GetControlsFilePath()
{
	std::filesystem::path Folder = GetProfileFolder();
	return Folder.empty() ? Folder : Folder / CONTROLSFILE_NAME;
}

static void LoadControlsFile()
{
	std::filesystem::path Path = GetControlsFilePath();
	ControlsFile File;
	if (Path.empty() || !File.Read(Path))
	{
		DebugLog("Controls: no %s, using the profile's", CONTROLSFILE_NAME);
		return;
	}

	for (int Joystick = -1; Joystick < *(int*)_NumJoysticks; Joystick++)
	{
		std::string Name = GetDeviceSection(Joystick);
		int Section = Name.empty() ? -1 : File.FindSection(Name);
		DebugLog("Controls: [%s] %s", Name.c_str(), Section < 0 ? "not in the file" : "loaded");
		if (Section < 0) continue;
		for (int Action = 0; Action < NUM_ACTIONS; Action++)
		{
			if (!IsFileAction(Action)) continue;
			const char* Key = ((DefaultActionBinding*)_DefaultActionBindings)[Action].ActionName;
			int Line = File.FindKey(Section, Key);
			if (Line < 0) continue;
			std::string Value = ControlsFile::GetLineValue(File.Lines[Line]);
			if (!SetBindingsValue(Action, Joystick, Value)) DebugLog("Controls: [%s] %s: unknown key or button in \"%s\", not changed", Name.c_str(), Key, Value.c_str());
		}
	}
}


void DeleteControlsFile()
{
	std::filesystem::path Path = GetControlsFilePath();
	if (Path.empty()) return;
	std::filesystem::path TempPath = Path;
	TempPath += ".tmp";
	std::error_code Error;
	for (auto& File : { Path, TempPath })
	{
		if (std::filesystem::remove(File, Error) || Error) DebugLog("Controls: deleted %s%s", File.string().c_str(), Error ? (" failed: " + Error.message()).c_str() : "");
	}
}

// --- Hooks
bool IsSavePending = false;

// A new profile's folder only exists once the game has saved, so the file is written after it (MemcardManager_SaveDone_Hook)
char* __fastcall PCControllerSettings_SaveData_Hook(PCControllerSettings* Settings, void*, char* Buffer, char* EndOfBuffer)
{
	IsSavePending = true;
	return hb_PCControllerSettings_SaveData(Settings, Buffer, EndOfBuffer);
}

void __fastcall PCControllerSettings_LoadData_Hook(PCControllerSettings* Settings, void*, SpeedScript* Script)
{
	hb_PCControllerSettings_LoadData(Settings, Script);

	// The profile doesn't have these: the defaults, instead of the last profile's
	for (int Action = NUM_SAVED_KEYBOARD_ACTIONS; Action < NUM_LISTED_ACTIONS; Action++)
	{
		memcpy(GetBinding(Action, -1, 0), ((DefaultActionBinding*)_DefaultActionBindings)[Action].Keyboard, sizeof(DefaultActionBinding::Keyboard));
	}
	ResetOtherBindings();
	LoadControlsFile();
}

// The game gets a key's text from Windows, or has its own for some. Esc has neither (the text is a control character), like F13 or the Windows keys.
void __cdecl GetBindingText_Hook(char* Text, size_t Size, int DeviceType, const int* Binding)
{
	hb_GetBindingText.fun(Text, Size, DeviceType, Binding);
	if (DeviceType == INPUTDEVICE_KEYBOARD && (BYTE)Text[0] < ' ') strncpy_s(Text, Size, GetKeyName(Binding[1]).c_str(), _TRUNCATE);
}

FeControllerConfig* ControlsScreen = nullptr; // Only for its slots, they exist as long as the screen
std::map<FEObject*, FEColor> GrayedTexts; // And their own colors

bool IsLockedControl(const FeControllerConfig* Screen, const ArrayDatum* Datum)
{
	return Screen && Datum && Screen->DeviceType == INPUTDEVICE_KEYBOARD && ((const ControlDatum*)Datum)->ActionText == GetActionNameHash(ACTION_HUDACTION_PAUSEREQUEST);
}

// The scroller's own grayed out state hides the selection, so only the texts change. Slots get another row when the list scrolls.
void __fastcall ControlSlot_Update_Hook(ControlSlot* Slot, void*, ControlDatum* Datum, bool IsSelected, FEObject* Cursor)
{
	hb_ControlSlot_Update(Slot, Datum, IsSelected, Cursor);
	bool IsLocked = IsLockedControl(ControlsScreen, Datum);
	for (FEObject* Text : { Slot->ActionText, Slot->KeyText })
	{
		if (!Text || !Text->pData) continue;
		auto Grayed = GrayedTexts.find(Text);
		if (IsLocked && Grayed == GrayedTexts.end())
		{
			FEColor Color = Text->pData->Col;
			GrayedTexts[Text] = Color;
			Color.r = Color.g = Color.b = CONTROLS_LOCKED_GRAY;
			FEObject_SetColor(Text, &Color, false);
		}
		else if (!IsLocked && Grayed != GrayedTexts.end())
		{
			FEObject_SetColor(Text, &Grayed->second, false);
			GrayedTexts.erase(Grayed);
		}
	}
}

void SaveControlsToIni_Install()
{
	hb_GetBindingText.fun = injector::MakeCALL(GETBINDINGTEXT_CALL, GetBindingText_Hook, true).get();
	hb_FeControllerConfig_CreateSlots.fun = injector::MakeCALL(FECONTROLLERCONFIG_CREATESLOTS_CALL, FeControllerConfig_CreateSlots_Hook, true).get();
	hb_FeControllerConfig_ToggleAssigning.fun = injector::MakeCALL(FECONTROLLERCONFIG_TOGGLEASSIGNING_CALL, FeControllerConfig_ToggleAssigning_Hook, true).get();
	hb_FeControllerConfig_ClearBinding.fun = injector::MakeCALL(FECONTROLLERCONFIG_CLEARBINDING_CALL, FeControllerConfig_ClearBinding_Hook, true).get();
	hb_ControlSlot_Update = injector::ReadMemory<decltype(hb_ControlSlot_Update)>(CONTROLSLOT_VTABLE_UPDATE, true);
	injector::WriteMemory<void*>(CONTROLSLOT_VTABLE_UPDATE, ControlSlot_Update_Hook, true);

	HookReferences(hb_GetNumListedActions, _GetNumListedActions, GetNumListedActions_Hook, GetNumListedActions_Calls);
	hb_PCControllerSettings_SaveData = injector::ReadMemory<decltype(hb_PCControllerSettings_SaveData)>(PCCONTROLLERSETTINGS_VTABLE_SAVEDATA, true);
	injector::WriteMemory<void*>(PCCONTROLLERSETTINGS_VTABLE_SAVEDATA, PCControllerSettings_SaveData_Hook, true);
	hb_PCControllerSettings_LoadData = injector::ReadMemory<decltype(hb_PCControllerSettings_LoadData)>(PCCONTROLLERSETTINGS_VTABLE_LOADDATA, true);
	injector::WriteMemory<void*>(PCCONTROLLERSETTINGS_VTABLE_LOADDATA, PCControllerSettings_LoadData_Hook, true);
	for (DWORD Slot : _MemcardManager_SaveDone_VTableSlots)
	{
		hb_MemcardManager_SaveDone = injector::ReadMemory<decltype(hb_MemcardManager_SaveDone)>(Slot, true); // The same function in both
		injector::WriteMemory<void*>(Slot, MemcardManager_SaveDone_Hook, true);
	}
}
