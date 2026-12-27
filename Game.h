#pragma once

#include "InGameFunctions.h"
#include "GTrigger.h"
#include "Settings.h"

struct ISimable;

inline int(*Game_GetRacerIndex)(ISimable* Simable) = (int(*)(ISimable*))ADDR(0x6086A0); // 1-based, -1 if not racing
inline void*(*Game_GetFirstPlayer)(int PlayerList) = (void*(*)(int))ADDR(0x41F330);

inline void(__cdecl* Game_NotifyRaceFinished)(ISimable* Simable) = (void(__cdecl*)(ISimable*))ADDR(0x612990); // PC: 0x660D20
void __cdecl Game_NotifyRaceFinished_Lua(ISimable* Simable);

void __cdecl Game_IsCrewVehicleLoaded(); // PC: 0x651FB0

unsigned int Game_PlayFinishCamera(const char* WinScene, const char* LoseScene);

void CompareFinishCamNIS_WonCodeCave();
void Game_NotifyCheckpointReached(ISimable* Simable, int Checkpoint);
void Game_BindNotifyCheckpointReached(bool UsePCRaceLogic);
void Game_SetRacerGoal(int RacerIndex, GTrigger* GoalTrigger);
void Game_SpawnPlayerWingman(int PlayerIndex, bool IsCareer, bool IsTutorial);
bool __fastcall Game_InitRacers_SpawnWingmen(void* OnlineManager, void*);

void __cdecl Game_DriftResetScore();
void __cdecl Game_PrecalculateDriftOpponentScores_Hook();

#define GAME_SETTIMEOFDAY ADDR(0x601C00) // bool __cdecl Game_SetTimeOfDay(GRuntimeInstance*) (PC: 0x64BD40)

int __cdecl Game_SetAllStaging_Hook(int Staging);

bool __cdecl Game_SetTimeOfDay_Hook(void* Race);
