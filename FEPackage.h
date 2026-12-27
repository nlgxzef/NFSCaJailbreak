#pragma once

#include "Defines.h"
#include "FEMinList.h"
#include "FEMsgTargetList.h"
#include "FEObject.h"

struct FEPackage : FENode
{
	bool bExecuting;
	bool bUseIdleList;
	bool bIsLibrary;
	bool bStartEqualsAccept;
	bool bErrorScreen;
	int Priority;
	unsigned int Controllers;
	unsigned int OldControllers;
	bool bInputEnabled;
	unsigned int VersionNumber;
	void* pEnginePtr; // FEngine*
	int iTickIncrement;
	char* pFilename;
	FEPackage* pParentPackage;
	unsigned int UserParam;
	FEMinList Objects; // FEObject
	FEMinList Responses; // FEMessageResponse
	unsigned int NumRequests;
	void* pRequests; // FEResourceRequest*
	unsigned int NumMsgTargets;
	FEMsgTargetList* pMsgTargets; // The objects that respond to each message
	FEMinList LibrariesUsed;
	unsigned int NumLibRefs;
	void* pLibRefs; // FELibraryRef*
	FEObject* pCurrentButton;
	FEButtonMap ButtonMap;
	char* pResourceNames;
	FEMinList Comments;
	FEObjectMouseState* MouseObjectStates;
	int NumMouseObjects;
};

inline void(__thiscall* FEPackage_BuildMouseObjectStateList)(FEPackage* Package) = (void(__thiscall*)(FEPackage*))ADDR(0x594930); // Frees the old one

inline FEObject*(__thiscall* FEPackage_FindObjectByHash)(FEPackage* Package, Hash NameHash) = (FEObject*(__thiscall*)(FEPackage*, Hash))ADDR(0x5945A0);
inline injector::hook_back<decltype(FEPackage_FindObjectByHash)> hb_FEPackage_FindObjectByHash;
FEObject* __fastcall FEPackage_FindObjectByHash_Hook(FEPackage* Package, void*, Hash NameHash);

#define FE_PACKAGE_PRIORITY_CLOSEST 0x68
static_assert(offsetof(FEPackage, Objects) == 0x44);
static_assert(offsetof(FEPackage, Responses) == 0x54);
static_assert(offsetof(FEPackage, NumMsgTargets) == 0x6C);
static_assert(offsetof(FEPackage, pCurrentButton) == 0x8C);
static_assert(offsetof(FEPackage, MouseObjectStates) == 0xAC);
static_assert(sizeof(FEPackage) == 0xB4);
