#include "stdafx.h"
#include "CameraAI.h"
#include "DebugLog.h"
#include "eViewPlatInfo.h"
#include "GlobalVariables.h"
#include "GTrigger.h"
#include "Interfaces.h"
#include "ScreenPrintf.h"
#include "Settings.h"

static bool WatchCarCameraOn = false; // View 1's, as of the last camera update

static bool IsCameraAction(const CameraAIDirector* Director, const char* Name)
{
	return Director->mAction && Director->mAction->vtable->GetName(Director->mAction)->mHash == Attrib_StringHash32(Name);
}

static void SetDesiredMode(CameraAIDirector* Director, const char* Name)
{
	Director->mDesiredMode.mHash = Attrib_StringHash32(Name);
	Director->mDesiredMode.mString = Name;
	DebugLog("DebugCamera: %s", Name);
}

// DebugMenuUtility::WatchCarCallback (PS3 0x15B538): the next active car, with its name on the screen for 3 seconds.
// PS3 stops at the ends of the list, this goes around. False if there's no other active car.
static bool SelectWatchCar(int Direction)
{
	VehicleList& List = GetVehicleList(VEHICLE_ALL);
	int NumCars = (int)List.Count;
	int& ToggleCar = *(int*)_WatchCar_ToggleCar;

	for (int i = 1; i < NumCars; i++)
	{
		int Car = (ToggleCar % NumCars + Direction * i + NumCars) % NumCars;
		IVehicle* Vehicle = List.Vehicles[Car];
		if (!Vehicle || !Vehicle->IsActive()) continue;

		ToggleCar = Car;
		const char* Name = Vehicle->GetVehicleName();
		if (ScreenPrintfDebugCamera && Name) ScreenPrintf(0, 0, 3.0f, "%s", Name);
		return true;
	}
	return false;
}

// CDActionDebugWatchCar::AquireTarget's (0x46A4B0) choice
IVehicle* GetWatchedCar()
{
	int ToggleCar = *(int*)_WatchCar_ToggleCar;
	unsigned int ToggleCarList = *(unsigned int*)_WatchCar_ToggleCarList;
	if (!WatchCarCameraOn || ToggleCar < 0 || ToggleCarList >= VEHICLE_MAX) return nullptr;

	VehicleList& List = GetVehicleList((eVehicleList)ToggleCarList);
	IVehicle* Vehicle = List.Count ? List.Vehicles[ToggleCar % List.Count] : nullptr;
	if (!Vehicle || !Vehicle->IsActive()) return nullptr;
	ISimable* Simable = Vehicle->GetSimable();
	return Simable && !Simable->IsPlayer() ? Vehicle : nullptr;
}

// CAMERAACTION_DEBUG: normal camera -> world camera -> watch car camera (if there are other cars) -> normal camera
static void SelectNextCamera(CameraAIDirector* Director)
{
	if (IsCameraAction(Director, CAMERA_ACTION_DRIVE)) SetDesiredMode(Director, CAMERA_ACTION_DEBUG);
	else if (IsCameraAction(Director, CAMERA_ACTION_DEBUGWATCHCAR)) SetDesiredMode(Director, CAMERA_ACTION_DRIVE);
	else if (IsCameraAction(Director, CAMERA_ACTION_DEBUG))
	{
		*(int*)_WatchCar_ToggleCarList = VEHICLE_ALL;
		*(int*)_WatchCar_ToggleCar = 0; // The first car after the player's
		if (!SelectWatchCar(1)) return; // Goes back to the normal camera by itself
		*(bool*)_CameraDebugWatchCar = true;
		SetDesiredMode(Director, CAMERA_ACTION_DEBUGWATCHCAR);
	}
}

// 0x46CF45 (CameraAI::Director::Update): Director::SelectDebugAction's part
void __fastcall CameraAIDirector_SelectAction_Hook(CameraAIDirector* Director, void*)
{
	static bool MoveHeld[2]; // Left, right

	ActionQueue* Queue = &Director->mInputQ;
	while (Queue->mNumElements > 0)
	{
		ActionData* Action = nullptr;
		ActionQueue_GetAction(Queue, &Action);
		if (Action && Director->mViewID == EVIEW_PLAYER1 && *(int*)_GameFlowManagerState == GAMEFLOW_STATE_RACING)
		{
			if (Action->mID == CAMERAACTION_DEBUG) SelectNextCamera(Director);
			else if (Action->mID == DEBUGACTION_MOVE_LEFT || Action->mID == DEBUGACTION_MOVE_RIGHT)
			{
				// Previous and next car. These are sent on the release too
				bool Right = Action->mID == DEBUGACTION_MOVE_RIGHT;
				bool Pressed = Action->mValue > 0.5f;
				if (Pressed && !MoveHeld[Right] && IsCameraAction(Director, CAMERA_ACTION_DEBUGWATCHCAR)) SelectWatchCar(Right ? 1 : -1);
				MoveHeld[Right] = Pressed;
			}
		}
		ActionQueue_PopAction(Queue);
	}

	hb_CameraAIDirector_SelectAction.fun(Director);
	if (Director->mViewID == EVIEW_PLAYER1) WatchCarCameraOn = IsCameraAction(Director, CAMERA_ACTION_DEBUGWATCHCAR);
}

void DebugCameras_Install()
{
	injector::WriteMemory<float>(_DebugCamera_TurboSpeed, DEBUGCAMERA_TURBOSPEED_PC, true); // GVR's is slower than the normal speed
	hb_CameraAIDirector_SelectAction.fun = injector::MakeCALL(CAMERAAI_DIRECTOR_SELECTACTION_CALL, CameraAIDirector_SelectAction_Hook, true).get();
}
