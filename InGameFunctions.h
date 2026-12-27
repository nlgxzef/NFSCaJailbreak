#pragma once

#include "Defines.h"
#include "GlobalVariables.h"

// Render
inline void(*GVRLoadingBar_Release)() = (void(*)())ADDR(0x6C59A0); // Releases the GVR loading bar vertex buffer (D3DPOOL_DEFAULT)
inline void(*D3DReset_ReleaseResources)() = (void(*)())ADDR(0x6D8590); // First D3DPOOL_DEFAULT release call before IDirect3DDevice9::Reset
inline void(*LoadDisplayConfig)() = (void(*)())ADDR(0x6C7010); // GVR's fixed cabinet video options
inline void(*sub_6CD210)() = (void(*)())ADDR(0x6CD210); // eRenderFrame, PC: sub_71BCA0
inline void(*ClampVideoOptions)() = (void(*)())ADDR(0x6C6CF0); // Limits video options to what the device supports
inline void(__stdcall* UpdateProjMatrix)(float* Matrix, float ProjW, float ProjH, float NearZ, float FarZ) = (void(__stdcall*)(float*, float, float, float, float))ADDR(0x6C54C0); // PC: 0x70F2F0
inline void*(__stdcall* FEngFindPackage)(const char* PackageName) = (void*(__stdcall*)(const char*))ADDR(0x541B60);
inline int(__thiscall* FEngQueuePackageMessage)(void* FEngManager, Hash Message, const char* PackageName, int Object) = (int(__thiscall*)(void*, Hash, const char*, int))ADDR(0x541CB0); // FEngManager: *0xA0B218
inline int(__cdecl* DrawFEPoly)(float* Poly, void* Texture, int Flags) = (int(__cdecl*)(float*, void*, int))ADDR(0x6CD720);
inline void(*eResetDevice)() = (void(*)())ADDR(0x6D9630);
inline float*(__stdcall* D3DXMatrixPerspectiveFovLH)(float* Matrix, float FovY, float Aspect, float NearZ, float FarZ) = (float*(__stdcall*)(float*, float, float, float, float))ADDR(0x796BEE); // 640x480 FE positions to the screen

// Game flow
inline void(*CloseEverything)() = (void(*)())ADDR(0x657440); // Shuts down the game, called at the end of main
inline void(*UnloadTrackAndRegion)() = (void(*)())ADDR(0x657380); // TrackLoader::Unload + RegionLoader::Unload, leaves the game flow at UNLOADING_REGION

// Hashing
inline unsigned int(*bStringHashUpper)(const char* String) = (unsigned int(*)(const char*))ADDR(0x456D90);
inline Hash(__cdecl* bStringHash)(const char* String) = (Hash(__cdecl*)(const char*))ADDR(0x456D30);
// The same at compile time, for global variables: they are set before the .exe check, so they can't call the game
consteval Hash bStringHashConst(const char* String)
{
	Hash Result = 0xFFFFFFFF;
	while (*String) Result = Result * 33 + (unsigned char)*String++;
	return Result;
}
inline Hash(__cdecl* bStringHashf)(const char* Format, ...) = (Hash(__cdecl*)(const char*, ...))ADDR(0x521370); // bStringHash of a formatted string
inline void*(__cdecl* GameMalloc)(size_t Size) = (void*(__cdecl*)(size_t))ADDR(0x645B50);
inline void(__cdecl* GameFree)(void* Memory) = (void(__cdecl*)(void*))ADDR(0x456BC0);

// Front End
inline bool(*IsOnline)() = (bool(*)())ADDR(0x65DF80);
inline Hash(*FEHashUpper)(const char* String) = (Hash(*)(const char*))ADDR(0x58F970);
inline const char*(*GetLocalizedString)(Hash StringHash) = (const char*(*)(Hash))ADDR(0x5267B0);
inline int(__cdecl* FEPrintfObject)(void* Object, const char* Format, ...) = (int(__cdecl*)(void*, const char*, ...))ADDR(0x53AB40); // Sets an FEString's text
inline int(__cdecl* FEngPrintf)(const char* PackageName, Hash Object, const char* Format, ...) = (int(__cdecl*)(const char*, Hash, const char*, ...))ADDR(0x549890);
inline void*(__cdecl* FEngFindObject)(const char* PackageName, Hash Object) = (void*(__cdecl*)(const char*, Hash))ADDR(0x5495A0);
inline int(__cdecl* FEPrintf)(const char* PackageName, void* Object, const char* Format, ...) = (int(__cdecl*)(const char*, void*, const char*, ...))ADDR(0x53AC20);

// NIS
inline unsigned int(*NIS_Play)(void* RuntimeInstance, const char* SceneName, const char* NISName, int Unknown, const char* Arg1, const char* Arg2) = (unsigned int(*)(void*, const char*, const char*, int, const char*, const char*))ADDR(0x604DC0);

// Events
inline void*(*EventSys_Event_Allocate)(int Size, int Priority) = (void*(*)(int, int))ADDR(0x518A00);
inline void*(__thiscall* EShowResults_EShowResults)(void* Event) = (void*(__thiscall*)(void*))ADDR(0x6255C0);

// Post race
inline void(*FE_ShowEncounterPostRaceScreen)(bool PlayerWon) = (void(*)(bool))ADDR(0x60EFB0);

// Loading screen
inline void*(__thiscall* ELoadingScreenOff_Constructor)(void* Event, int LoadingRequest) = (void*(__thiscall*)(void*, int))ADDR(0x61FBC0); // PC: 0x66E1A0

// AI
inline void(__thiscall* AITarget_Aquire)(void* AITarget, float* Position, float* Direction, bool Arg) = (void(__thiscall*)(void*, float*, float*, bool))ADDR(0x41E2B0);
inline void(__thiscall* AIPathFinder_Cancel)(void* PathFinder) = (void(__thiscall*)(void*))ADDR(0x77DA60);

// Online
inline bool(__thiscall* OnlineManager_IsOnlineRace)(void* OnlineManager) = (bool(__thiscall*)(void*))ADDR(0x73BFD0);

// AIActionRaceBase
inline float(__cdecl* GetSpeedLimit)(float Curvature, float MinSpeed, float Scale, float MaxSpeed) = (float(__cdecl*)(float, float, float, float))ADDR(0x405050); // PC: 0x408C80

// Hermes
inline void(__thiscall* Hermes_Message_Enqueue)(void* Message, Hash Channel, int Unknown) = (void(__thiscall*)(void*, Hash, int))ADDR(0x51A620);
