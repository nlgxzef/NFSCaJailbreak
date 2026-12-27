#include "stdafx.h"
#include "GameDevice.h"
#include "JoystickBindings.h"

// IDirectInputDevice8::EnumObjects callback, PC sub_679270
BOOL CALLBACK JoystickBindings_FoundObject(LPCDIDEVICEOBJECTINSTANCEA, LPVOID Found)
{
	*(bool*)Found = true;
	return DIENUM_STOP;
}

// PC sub_67A0F0
bool Joystick_HasPOV(int JoystickIndex)
{
	InputDevice* Device = GetJoystickDevice(JoystickIndex);
	bool Found = false;
	if (Device) Device->DirectInputDevice->EnumObjects(JoystickBindings_FoundObject, &Found, DIDFT_POV);
	return Found;
}

BOOL CALLBACK JoystickBindings_FoundRotationZ(LPCDIDEVICEOBJECTINSTANCEA Object, LPVOID Found)
{
	static const GUID RzAxis = { 0xA36D02E3, 0xC9F3, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } }; // GUID_RzAxis
	if (Object->guidType != RzAxis) return DIENUM_CONTINUE;
	*(bool*)Found = true;
	return DIENUM_STOP;
}

// Xbox controllers don't: their right stick is rotation X and Y, and axis Z is both triggers
bool Joystick_HasRotationZ(int JoystickIndex)
{
	InputDevice* Device = GetJoystickDevice(JoystickIndex);
	bool Found = false;
	if (Device) Device->DirectInputDevice->EnumObjects(JoystickBindings_FoundRotationZ, &Found, DIDFT_AXIS);
	return Found;
}

// The actions after PC's layouts, mostly the debug cameras': the game's own bindings. Their look controls are the right stick of controllers that have it on axis Z and rotation Z.
// An axis the controller doesn't have reads 0, all the way to one side, so the world camera turned by itself with Xbox controllers.
static void SetJoystickDebugBindings(int JoystickIndex)
{
	for (int Action = JOYSTICK_BINDING_ACTIONS; Action < NUM_ACTIONS; Action++)
	{
		int(*Slots)[3] = &((ActionBinding*)_ActionBindings)[Action].Bindings[2 * JoystickIndex + 2];
		memcpy(Slots, ((DefaultActionBinding*)_DefaultActionBindings)[Action].Joystick, sizeof(DefaultActionBinding::Joystick));
		for (int i = 0; i < 2; i++) if (Slots[i][0]) Slots[i][1] = JoystickIndex;
	}
	if (Joystick_HasRotationZ(JoystickIndex)) return;

	static const struct { int Action, Type, Code; } XboxBindings[] =
	{
		{ ACTION_SC_NUMPAD9, BINDING_ROTATION_LOW, 1 }, { ACTION_SC_NUMPAD3, BINDING_ROTATION_HIGH, 1 }, // Right stick up and down
		{ ACTION_SC_NUMPAD0, BINDING_ROTATION_LOW, 0 }, { ACTION_SC_DECIMAL, BINDING_ROTATION_HIGH, 0 }, // Left and right
		{ ACTION_SC_NUMPAD1, BINDING_BUTTON, 5 }, // RB, with LB for numpad 7. The game's is button 7, Back
	};
	for (auto& Binding : XboxBindings)
	{
		int* Slot = ((ActionBinding*)_ActionBindings)[Binding.Action].Bindings[2 * JoystickIndex + 2];
		Slot[0] = Binding.Type;
		Slot[1] = JoystickIndex;
		Slot[2] = Binding.Code;
	}
}

// 0x4874DA (options reset), 0x56E7A9 (controller config restore defaults), 0x63211C (GameDevice init, per joystick)
// PC sub_689550: sets the default bindings of a joystick by its product name. GVR replaced it with an empty function, so joysticks had no bindings.
void __stdcall GameDevice_SetJoystickDefaultBindings(int JoystickIndex)
{
	InputDevice* Device = GetJoystickDevice(JoystickIndex);
	const char* Name = (!Device || Device == (InputDevice*)-4) ? (const char*)_EmptyString : Device->Name;
	unsigned int NameHash = bStringHashUpper(Name);

	const JoystickBinding(*Bindings)[2] = 0;
	for (int i = 0; i < sizeof(JoystickBindingLayouts) / sizeof(JoystickBindingLayouts[0]) && !Bindings; i++)
	{
		for (int h = 0; h < JoystickBindingLayouts[i].NumHashes; h++)
		{
			if (JoystickBindingLayouts[i].Hashes[h] == NameHash)
			{
				Bindings = JoystickBindingLayouts[i].Bindings;
				break;
			}
		}
	}
	if (!Bindings) Bindings = Joystick_HasPOV(JoystickIndex) ? JoystickBindingDefaultWithPOV : JoystickBindingDefault;

	for (int Action = 0; Action < JOYSTICK_BINDING_ACTIONS; Action++)
	{
		ActionBinding* Binding = &((ActionBinding*)_ActionBindings)[Action];
		for (int i = 0; i < 2; i++)
		{
			int* Slot = Binding->Bindings[2 * JoystickIndex + 2 + i];
			Slot[0] = Bindings[Action][i].Type;
			Slot[1] = Bindings[Action][i].Type ? JoystickIndex : 0;
			Slot[2] = Bindings[Action][i].Code;
		}
	}
	SetJoystickDebugBindings(JoystickIndex);
}

enum : DWORD { ASM_632125 = ADDR(0x632125) };
// 0x63211C (GameDevice init, joystick loop): PC calls sub_689550 for each joystick here, GVR removed the call
void __declspec(naked) GameDevice_InitJoystickCodeCave()
{
	_asm
	{
		push ebx
		call GameDevice_SetJoystickDefaultBindings
		add ebx, 1
		add ebp, 0x230
		push ASM_632125
		retn
	}
}

// --- Assigning controls: GVR removed PC's code for it (sub_680E50, sub_680920, sub_67A130), so the controller options waited for a key forever
typedef int BindingSlot[3];

static bool IsSameBinding(const BindingSlot& A, const BindingSlot& B) { return !memcmp(A, B, sizeof(BindingSlot)); }
static void SetBinding(BindingSlot& Slot, const BindingSlot& Binding) { memcpy(Slot, Binding, sizeof(BindingSlot)); }
static void ClearBinding(BindingSlot& Slot) { memset(Slot, 0, sizeof(BindingSlot)); }
static ActionBinding* GetActionBindings() { return (ActionBinding*)_ActionBindings; }

// PC sub_67A130
static void AssignBinding(GameDevice* Device, const BindingSlot& Binding)
{
	int First = Device->AssignDevice == INPUTDEVICE_JOYSTICK ? 2 * Device->AssignJoystick + 2 : 0;
	int Second = First + 1;
	BindingSlot* Bindings = GetActionBindings()[Device->AssignAction].Bindings;

	if (Device->AssignSlot == Second && Bindings[First][0] == BINDING_NONE) SetBinding(Bindings[First], Binding);
	else if (Device->AssignSlot == Second && IsSameBinding(Bindings[First], Binding)) ClearBinding(Bindings[Second]);
	else
	{
		if (Device->AssignSlot == First && IsSameBinding(Bindings[Second], Binding)) ClearBinding(Bindings[Second]);
		SetBinding(Bindings[Device->AssignSlot], Binding);
	}

	// The other actions lose it
	for (int Action = 0; Action < NUM_LISTED_ACTIONS; Action++)
	{
		if (Action == Device->AssignAction) continue;
		Bindings = GetActionBindings()[Action].Bindings;
		if (IsSameBinding(Bindings[First], Binding))
		{
			SetBinding(Bindings[First], Bindings[Second]);
			ClearBinding(Bindings[Second]);
		}
		else if (IsSameBinding(Bindings[Second], Binding)) ClearBinding(Bindings[Second]);
	}

	if (Device->AssignAction == ACTION_HUDACTION_SCREENSHOT) Device->CanTakeScreenshot = false;
}

// An axis pushed all the way to one side, from somewhere else than where it rests
static bool GetPushedAxis(const DWORD* Values, const DWORD* RestValues, int Count, int LowType, int HighType, BindingSlot& Binding)
{
	for (int i = 0; i < Count; i++)
	{
		if (Values[i] == RestValues[i]) continue;
		if (Values[i] > 0x200 && Values[i] < 0xFDFF) continue;
		Binding[0] = Values[i] <= 0x200 ? LowType : HighType;
		Binding[2] = i;
		return true;
	}
	return false;
}

// PC sub_680920
static bool GetJoystickBinding(const InputEvent* Event, BindingSlot& Binding)
{
	const JoystickState* State = Event->Device->vtable->GetState(Event->Device);
	const JoystickState* Rest = &(*(JoystickState**)_JoystickRestStates)[Binding[1]];

	switch (Event->Object)
	{
	case INPUTOBJECT_BUTTON:
		Binding[0] = BINDING_BUTTON;
		Binding[2] = Event->Code;
		return true;
	case INPUTOBJECT_AXIS:
		return GetPushedAxis(State->Axes, Rest->Axes, _countof(State->Axes), BINDING_AXIS_LOW, BINDING_AXIS_HIGH, Binding);
	case INPUTOBJECT_ROTATION:
		return GetPushedAxis(State->Rotation, Rest->Rotation, _countof(State->Rotation), BINDING_ROTATION_LOW, BINDING_ROTATION_HIGH, Binding);
	case INPUTOBJECT_SLIDER:
		return GetPushedAxis(State->Sliders, Rest->Sliders, _countof(State->Sliders), BINDING_SLIDER_LOW, BINDING_SLIDER_HIGH, Binding);
	case INPUTOBJECT_POV:
	{
		if (Event->Code < 0 || Event->Code >= _countof(State->POVs)) return false;
		DWORD Angle = State->POVs[Event->Code];
		if (Angle > 27000 || Angle % 9000) return false; // Centered or diagonal
		Binding[0] = BINDING_POV;
		Binding[2] = Angle / 9000;
		return true;
	}
	}
	return false;
}

// PC sub_680E50
static void AssignPressedControl(GameDevice* Device)
{
	InputManager* Manager = *(InputManager**)_InputManager;
	Manager->vtable->Update(Manager);
	while (InputEvent* Event = Manager->vtable->GetNextEvent(Manager))
	{
		if (!Device->IsAssigning) continue; // Only the first one

		if (Event->Device->Type == INPUTDEVICE_KEYBOARD)
		{
			if (Event->Code != DIK_ESCAPE) // Cancels
			{
				if (Device->AssignDevice != INPUTDEVICE_KEYBOARD || Event->Type != INPUTEVENT_PRESSED) continue;
				BindingSlot Binding = { BINDING_KEY, Event->Code, 0 };
				const BindingSlot* Pause = GetActionBindings()[ACTION_HUDACTION_PAUSEREQUEST].Bindings; // Can't be changed in the controller options, so it can't lose its key either (another one than Esc in Controls.ini)
				if (IsSameBinding(Pause[0], Binding) || IsSameBinding(Pause[1], Binding)) continue;
				AssignBinding(Device, Binding);
			}
		}
		else if (Event->Device->Type == INPUTDEVICE_JOYSTICK)
		{
			if (Device->AssignDevice != INPUTDEVICE_JOYSTICK || Event->Device->Index != Device->AssignJoystick) continue;
			if (Event->Type != INPUTEVENT_PRESSED && Event->Type != INPUTEVENT_MOVED) continue;
			BindingSlot Binding = { BINDING_NONE, Device->AssignJoystick, 0 };
			if (!GetJoystickBinding(Event, Binding)) continue;
			AssignBinding(Device, Binding);
		}
		else continue;
		Device->IsAssigning = false;
	}
}

// "Play Next Song" in the controller options is FE_ACTION_B2, for the menus. Races use HUDACTION_NEXTSONG, which isn't in the list (PC too): it follows the listed one,
// unless a controller's button is for something else in races too (the default bindings have some).
static void UpdateNextSongBindings()
{
	ActionBinding* Actions = GetActionBindings();
	int NumSlots = 2 + 2 * *(int*)_NumJoysticks;
	for (int Slot = 0; Slot < NumSlots; Slot++)
	{
		const BindingSlot& Listed = Actions[ACTION_PLAY_NEXT_SONG].Bindings[Slot];
		bool IsShared = false;
		for (int Action = 0; Slot >= 2 && Action < NUM_LISTED_ACTIONS && !IsShared; Action++)
		{
			if (Action == ACTION_PLAY_NEXT_SONG) continue;
			const BindingSlot* Bindings = Actions[Action].Bindings;
			IsShared = IsSameBinding(Bindings[Slot & ~1], Listed) || IsSameBinding(Bindings[Slot | 1], Listed);
		}
		if (IsShared) ClearBinding(Actions[ACTION_HUDACTION_NEXTSONG].Bindings[Slot]);
		else SetBinding(Actions[ACTION_HUDACTION_NEXTSONG].Bindings[Slot], Listed);
	}
}

void __fastcall GameDevice_PollDevice_Hook(GameDevice* Device)
{
	if (Device->IsAssigning)
	{
		if (!Device->IsDisabled && *(int*)_IsGameWindowActive) AssignPressedControl(Device);
		return;
	}
	UpdateNextSongBindings();
	hb_GameDevice_PollDevice(Device);
}

void GameDevice_AssignControls_Install()
{
	hb_GameDevice_PollDevice = injector::ReadMemory<decltype(hb_GameDevice_PollDevice)>(GAMEDEVICE_VTABLE_POLLDEVICE, true);
	injector::WriteMemory<void*>(GAMEDEVICE_VTABLE_POLLDEVICE, GameDevice_PollDevice_Hook, true);
}
