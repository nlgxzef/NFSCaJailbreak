#pragma once

// GVR's LeaderBoard::Update (0x57F730, ctor 0x58CD20) fills the racer list, then hides the leaderboard group unless GVR's intro NIS script runs:
// GVR's HUD shows the position elsewhere. Drift races use DriftScores, so only they had a leaderboard on the PC HUD.
#define LEADERBOARD_VTABLE_UPDATE ADDR(0x8C3DC4) // LeaderBoard vtable 0x8C3DC0, slot 1: Update(IPlayer*)
#define LEADERBOARD_GROUP 48 // FEObject*, the leaderboard group (0x5ED609A1)
inline void(__thiscall* LeaderBoard_Update)(void* LeaderBoard, void* Player) = (void(__thiscall*)(void*, void*))ADDR(0x57F730);
inline injector::hook_back<decltype(LeaderBoard_Update)> hb_LeaderBoard_Update;
void __fastcall LeaderBoard_Update_Hook(void* LeaderBoard, void*, void* Player);
