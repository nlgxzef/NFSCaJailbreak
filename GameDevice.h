#pragma once

#include "InGameFunctions.h"
#include "JoystickBindings.h"
#include "Defines.h"
#include "GlobalVariables.h"

#define NUM_ACTION_BINDINGS 72
#define NUM_LISTED_ACTIONS 29 // The ones with a name in the language files: the controller options can list these, the rest are for menus and debugging
#define ACTION_PLAY_NEXT_SONG 23 // FE_ACTION_B2, the list's "Play Next Song"
#define ACTION_HUDACTION_NEXTSONG 48 // The one races use
#define ACTION_SC_W 49 // The SC_ ones are for the debug cameras. Nothing uses W, A, S, D and numpad 5
#define ACTION_SC_A 50
#define ACTION_SC_S 51
#define ACTION_SC_D 52
#define ACTION_SC_BACKSLASH 55
#define ACTION_DEBUG_ACTION_TOGGLECAM 56 // Nothing uses these two
#define ACTION_DEBUG_ACTION_TOGGLECARCOLOR 57
#define ACTION_SC_BACK 58
#define ACTION_SC_NUMPAD1 59
#define ACTION_SC_NUMPAD3 61
#define ACTION_SC_NUMPAD5 63
#define ACTION_SC_NUMPAD9 67
#define ACTION_SC_NUMPAD0 68
#define ACTION_SC_DECIMAL 69
#define NUM_ACTIONS 72

enum eInputDeviceType : int
{
	INPUTDEVICE_KEYBOARD = 1,
	INPUTDEVICE_MOUSE = 2,
	INPUTDEVICE_JOYSTICK = 3,
};

// Type of a binding
enum eBindingType : int
{
	BINDING_NONE = 0,
	BINDING_KEY = 1,
	BINDING_BUTTON = 2,
	BINDING_POV = 3, // Code: 0 = up, 1 = right, 2 = down, 3 = left
	BINDING_AXIS_LOW = 4, // Code: 0 = X, 1 = Y, 2 = Z
	BINDING_AXIS_HIGH = 5,
	BINDING_ROTATION_LOW = 6,
	BINDING_ROTATION_HIGH = 7,
	BINDING_SLIDER_LOW = 8,
	BINDING_SLIDER_HIGH = 9,
};

// What InputDevice::GetState returns for a joystick
struct JoystickState
{
	DWORD Axes[3];
	DWORD Buttons[128];
	DWORD Rotation[3];
	DWORD Sliders[2];
	DWORD POVs[4];
};

static_assert(sizeof(JoystickState) == 560);

struct InputDevice;
struct InputDevice_vtable
{
	void* Destructor;
	JoystickState* (__thiscall* GetState)(InputDevice* Device);
};

// PC/Arcade only (DirectInput)
struct InputDevice
{
	InputDevice_vtable* vtable;
	int Unknown4;
	eInputDeviceType Type;
	int Index;
	BYTE Unknown16[260];
	char Name[MAX_PATH]; // DirectInput product name
	IDirectInputDevice8A* DirectInputDevice;
};

static_assert(offsetof(InputDevice, Type) == 8);
static_assert(offsetof(InputDevice, Name) == 276);
static_assert(offsetof(InputDevice, DirectInputDevice) == 536);

// _DefaultActionBindings, copied to every device by GameDevice::GameDevice
struct DefaultActionBinding
{
	const char* ActionName;
	int Keyboard[2][3]; // Type (1 = key), DirectInput key code
	int Joystick[2][3];
};

static_assert(sizeof(DefaultActionBinding) == 52);

// _ActionBindings
struct ActionBinding
{
	int (*Bindings)[3]; // [2 + 2 * NumJoysticks]: 2 keyboard slots, then 2 per joystick. Type, joystick index (keyboard: key), code (keyboard: 0)
	const char* ActionName; // Of the next action: the game's list starts with a name, at _ActionBindings - 4
};

static_assert(sizeof(ActionBinding) == 8);

struct InputEvent
{
	int Unknown0;
	InputDevice* Device;
	int Type; // eInputEventType
	int Object; // eInputEventObject
	int Code;
};

enum eInputEventType : int
{
	INPUTEVENT_PRESSED = 2,
	INPUTEVENT_MOVED = 4,
};

enum eInputEventObject : int
{
	INPUTOBJECT_BUTTON = 1,
	INPUTOBJECT_AXIS = 3,
	INPUTOBJECT_ROTATION = 4,
	INPUTOBJECT_SLIDER = 5,
	INPUTOBJECT_POV = 6,
};

struct InputManager;
struct InputManager_vtable
{
	void* Initialize;
	void* Shutdown;
	void(__thiscall* Update)(InputManager* Manager);
	void* Unknown12[3];
	InputEvent* (__thiscall* GetNextEvent)(InputManager* Manager);
};

static_assert(offsetof(InputManager_vtable, GetNextEvent) == 24);

struct InputManager
{
	InputManager_vtable* vtable;
};

struct GameDevice
{
	void* vtable;
	BYTE Unknown4[32];
	int IsDisabled; // PollDevice does nothing unless it's 0
	BYTE Unknown40[6164];
	bool IsAssigning; // Waits for a key or button for the controller options (StartAssigning, 0x62B7C0)
	eInputDeviceType AssignDevice;
	int AssignJoystick;
	int AssignSlot; // Of ActionBinding::Bindings
	int AssignAction;
	bool CanTakeScreenshot; // Its key was let go since the last one
};

static_assert(offsetof(GameDevice, IsDisabled) == 36);
static_assert(offsetof(GameDevice, IsAssigning) == 6204);
static_assert(offsetof(GameDevice, AssignDevice) == 6208);
static_assert(offsetof(GameDevice, AssignAction) == 6220);
static_assert(offsetof(GameDevice, CanTakeScreenshot) == 6224);

#define _InputManager ADDR(0xA1F0F4) // InputManager*
#define _JoystickRestStates ADDR(0xA1F0FC) // JoystickState* [NumJoysticks], read at startup
#define _IsGameWindowActive ADDR(0xA79068) // int (PC: 0xAB0AD0)
#define GAMEDEVICE_VTABLE_POLLDEVICE ADDR(0x8D6C28) // GameDevice::PollDevice, 0x639E30 (PC: 0x692240)

inline InputDevice* GetJoystickDevice(int Index) { return ((InputDevice**)_JoystickDevices)[Index]; }

bool Joystick_HasPOV(int JoystickIndex);
bool Joystick_HasRotationZ(int JoystickIndex);
void __stdcall GameDevice_SetJoystickDefaultBindings(int JoystickIndex);
void GameDevice_InitJoystickCodeCave();

inline void(__thiscall* hb_GameDevice_PollDevice)(GameDevice* Device) = nullptr;
void __fastcall GameDevice_PollDevice_Hook(GameDevice* Device);
void GameDevice_AssignControls_Install();
