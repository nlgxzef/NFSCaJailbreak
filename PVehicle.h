#pragma once

#include "Interfaces.h"
#include "Defines.h"
#include "IVehicle.h"
#include "UTLCOMIUnknown.h"

// --- Perfect launch like PC ([Fixes] PerfectLaunch) ---
// PVehicle::Launch runs for every racer when the countdown ends (Game_NotifyCountdownDone, called by the race script).
// PC and PS3 start the perfect launch there when the revs were in the launch range at GO (PVehicle::DoStaging measures it during the countdown):
// EngineRacer::OnTaskSimulate then gives full throttle and the launch torque for 4.5 s (PVehicle::GetPerfectLaunch).
// GVR cut that branch, so the launch never started and the revs fell back at GO.
// The EPerfectLaunch event PC fires there isn't in the arcade (only its EventSys data at 0x8D12D0 is left). Its handler (PC: the event's destructor 0x685AE0,
// PS3: EPerfectLaunch::~EPerfectLaunch) runs here instead: the car's perfect launch render event and the PERFECT LAUNCH! flasher.
#define LANGHASH_PERFECT_LAUNCH 0xB1E2E5C2 // "PERFECT LAUNCH!" (InGame language file, PC and arcade)
#define FLASHER_GENERIC_SCRIPT 0x8AB83EDB // The script PC's and the arcade's generic flashers use (HUD_ShowMessage)

struct IEngine : UTLCOMIUnknown
{
	float GetRPM() { return VCall<float>(this, 1); }
};

// PVehicle::LaunchState (PS3 symbol)
struct PVehicleLaunchState
{
	float Time;   // Seconds of launch torque left
	float Amount; // How well the revs were in the launch range at GO, 0.5 to 1
};

// PVehicle seen from its IVehicle base, the this of its IVehicle methods (PS3 names, PS3 offsets are 0xDC higher)
struct PVehicle_IVehicle : IVehicle
{
	BYTE Unknown08[0x38];
	IEngine* mEngine;
	BYTE Unknown44[0x4C];
	DriverClass mDriverClass;
	BYTE Unknown94[0x19];
	bool mStaging;
	BYTE UnknownAE[2];
	PVehicleLaunchState mPerfectLaunch;
};

static_assert(offsetof(PVehicle_IVehicle, mEngine) == 0x40);
static_assert(offsetof(PVehicle_IVehicle, mDriverClass) == 0x90);
static_assert(offsetof(PVehicle_IVehicle, mStaging) == 0xAD);
static_assert(offsetof(PVehicle_IVehicle, mPerfectLaunch) == 0xB0);

#define PVEHICLE_LAUNCH_TIME 4.5f
#define _PVehicle_IVehicle_vtable_Launch ADDR(0x8E3B20) // PVehicle::Launch 0x680820, PC: 0x6C60C0

void PVehicle_PerfectLaunch_Install();

#define _PVehicle_IVehicle_vtable_SetVehicleOnGround ADDR(0x8E3B74) // PVehicle::SetVehicleOnGround 0x68C130, PC: 0x6D1100

void PVehicle_NoResetAtGo_Install();

inline void(__thiscall* PVehicle_Construct)(void* Instance, Hash VehicleKey, int Arg) = (void(__thiscall*)(void*, Hash, int))ADDR(0x40A310);
inline void(__thiscall* PVehicle_Copy)(void* Instance, void* Source) = (void(__thiscall*)(void*, void*))ADDR(0x402590);
inline void(__thiscall* PVehicle_Destruct)(void* Instance) = (void(__thiscall*)(void*))ADDR(0x402D50);
inline bool(__cdecl* PVehicle_ApplyPresetPhysics)(void* PVehicle, void* PresetPhysics) = (bool(__cdecl*)(void*, void*))ADDR(0x68CDF0);
inline void(__cdecl* PVehicle_GetUpgradePackage)(void* PVehicle, void* Package) = (void(__cdecl*)(void*, void*))ADDR(0x683220);
inline bool(__cdecl* PVehicle_ApplyUpgradePackage)(void* PVehicle, void* Package) = (bool(__cdecl*)(void*, void*))ADDR(0x689480);
inline void(__cdecl* PVehicle_ReleaseUpgrades)(void* PVehicle) = (void(__cdecl*)(void*))ADDR(0x67E500);

// GvrLoadCarOverrides (0x686F90, cdecl CarType, IsPlayer, UseCarType, a4) picks the player's caroverride ini from GVRGetPlayersCarClass (0x6402D0),
// which only knows the -car / preset command line car: without one (front end races, Arcade Career) it logs "could not determine player's car class"
// and the player's car gets no GVR override. [Fixes] GVRPlayerCarClass: the class comes from the car type then, as for remote players.
#define PVEHICLE_LOADCAROVERRIDES_CALL ADDR(0x696634) // PVehicle_Construct

inline injector::hook_back<int(__thiscall*)(BYTE*, int)> hb_PVehicle_SetDriverStyle;
int __fastcall PVehicle_SetDriverStyle_Log(BYTE* Vehicle, void*, int Style);

extern bool SetAllStagingAtGo;
