#pragma once

// Game.NotifyRaceFinished (Lua): PC uses the first player's car when the script passes none (nil); GVR dropped that and reads the null simable at 0x6129AD.
// The canyon duel's script calls it with nil when the player wins.
#define LUABINDERY_NOTIFYRACEFINISHED_PUSH ADDR(0x61AFFF) // LuaBindery::BindCustomMethods: push offset Game_NotifyRaceFinished, the immediate

// Game.IsCrewVehicleLoaded (Lua): sends MLoadingComplete once the career vehicle's model is loaded, the defector car scripts hide the loading screen on it.
// GVR's (0x605D90) only runs when there's no career (and reads a null GCareer then), so the loading screen after a crew boss's defector car never goes away.
#define LUABINDERY_ISCREWVEHICLELOADED_PUSH ADDR(0x61BEFF) // LuaBindery::BindCustomMethods: push offset Game.IsCrewVehicleLoaded, the immediate

// --- No car reset at GO like PC ([Fixes] NoResetAtGo) ---
// Game_SetAllStaging (0x6091D0, PC: 0x656430, called by the race script when the countdown starts and ends) puts a car on the ground with
// IVehicle::SetVehicleOnGround only for rolling starts on PC. GVR's calls it for the player and every racer each time, also at GO.
// PVehicle::SetVehicleOnGround resets every physics behavior (PhysicsObject::ResetBehavior), so at GO the engines fell back to idle and the perfect launch was cleared.
// Only the call at GO is skipped: the one when the countdown starts puts the cars on the grid.
#define _LuaBindery_Game_SetAllStaging ADDR(0x61B1E8)              // push offset Game_SetAllStaging in LuaBindery::BindCustomMethods
