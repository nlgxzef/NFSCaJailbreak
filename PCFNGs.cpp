#include "stdafx.h"
#include "PCFNGs.h"
#include "InGameFunctions.h"
#include "Settings.h"
#include "DebugLog.h"
#include "UserProfile.h"
#include "ArcadeCareer.h"
#include "CustomStrings.h"
#include "Interfaces.h"
#include "ScreenPrintf.h"
#include "GlobalVariables.h"
#include "FEPackageManager.h"

#include <set>
#include <map>
#include <unordered_map>

namespace PCFNGs
{
	// A screen with a PC package (<name>_PC.fng) and GVR's: whichever should be used answers to <name>.fng, the other one gets a hidden name.
	// Both stay loaded, so the choice can change between races (PCFNGs = 1: GVR's HUD in Arcade Career races).
	struct PackagePair
	{
		std::string BaseName; // <name>.fng
		DWORD* PCChunk = nullptr;
		DWORD* GVRChunk = nullptr;
		std::string GVRName; // GVR's own name (uncompressed)
		Hash GVRNameHash = 0; // GVR's name hash (compressed)
		bool PCActive = false;
	};
	static std::map<Hash, PackagePair> Pairs; // By FEHashUpper(<name>.fng)
	static std::map<Hash, std::unordered_map<Hash, FEObjType>> GVRObjectTypes; // GVR's objects by package name hash: object name hash -> type
	static std::map<std::pair<Hash, Hash>, FEObject*> StandIns; // (package name hash, object name hash) -> hidden stand-in

	// The objects of GVR's package (uncompressed only): the "Ot" type tag is followed by the "Oh" name hash tag
	static void ReadGVRObjectTypes(DWORD* Chunk, const char* BaseName)
	{
		if (Chunk[0] != BCHUNK_FENG_PACKAGE)
		{
			DebugLog("PCFNGs: %s is compressed, GVR's objects missing from the PC package get no stand-ins", BaseName);
			return;
		}
		BYTE* Data = (BYTE*)(Chunk + 2);
		unsigned int Size = Chunk[1];
		auto& Types = GVRObjectTypes[FEHashUpper(BaseName)];
		for (unsigned int i = 0; i + 16 <= Size; i += 4)
		{
			DWORD* Tags = (DWORD*)(Data + i);
			if (Tags[0] == FENG_TAG_OBJECT_TYPE && Tags[2] == FENG_TAG_OBJECT_HASH) Types[Tags[3]] = (FEObjType)Tags[1];
		}
		DebugLog("PCFNGs: %s (GVR) has %u objects", BaseName, (unsigned int)Types.size());
	}

	static FEObject* FindTemplate(FEMinList& Objects, FEObjType Type)
	{
		FEObject* Best = nullptr;
		FELIST_FOR(Objects, FEObject, Object)
		{
			if (Object->Type == Type && (Type != FE_Group || !((FEGroup*)Object)->Children.numElements)) return Object;
			if (Object->Type == Type && (!Best || ((FEGroup*)Object)->Children.numElements < ((FEGroup*)Best)->Children.numElements)) Best = Object;
			if (Object->Type == FE_Group)
				if (FEObject* Child = FindTemplate(((FEGroup*)Object)->Children, Type))
					if (Type != FE_Group || !((FEGroup*)Child)->Children.numElements) return Child;
		}
		return Best;
	}

	// An object only GVR's package has: a hidden copy of one of the PC package's objects of the same type, never drawn
	FEObject* GetStandIn(FEPackage* Package, Hash NameHash)
	{
		auto Types = GVRObjectTypes.find(Package->nameHash);
		if (Types == GVRObjectTypes.end()) return nullptr;
		auto Type = Types->second.find(NameHash);
		if (Type == Types->second.end()) return nullptr;

		FEObject*& StandIn = StandIns[{ Package->nameHash, NameHash }];
		if (StandIn) return StandIn;

		FEObject* Template = FindTemplate(Package->Objects, Type->second);
		if (!Template)
		{
			DebugLog("PCFNGs: %s has no type %d object to stand in for GVR's %08X", Package->name, Type->second, NameHash);
			return nullptr;
		}
		StandIn = (*(FEObject*(__thiscall**)(FEObject*, bool))(*(DWORD*)Template + FEOBJECT_VTABLE_CLONE * 4))(Template, false);
		if (!StandIn) return nullptr;
		StandIn->NameHash = NameHash;
		StandIn->Flags |= FEOBJECT_FLAG_HIDDEN;
		StandIn->next = StandIn->prev = nullptr; // In no list, so the package never draws or ticks it
		if (StandIn->Type == FE_Group) ((FEGroup*)StandIn)->Children = { ((FEGroup*)StandIn)->Children.vtable, 0, nullptr, nullptr };
		DebugLog("PCFNGs: %s: hidden stand-in for GVR's %08X (type %d)", Package->name, NameHash, StandIn->Type);
		return StandIn;
	}

	static char* GetName(DWORD* Chunk) { return Chunk[0] == BCHUNK_FENG_PACKAGE ? (char*)(Chunk + 2) + FENG_PACKAGE_NAME : nullptr; }

	// <name>.fng -> <name>_PC.fng (the PC package's own name, which its buffer held) or <name>_GVR.fng
	static std::string WithSuffix(const std::string& Name, const char* Suffix)
	{
		std::string Result = Name;
		size_t Dot = Result.rfind('.');
		Result.insert(Dot == std::string::npos ? Result.size() : Dot, Suffix);
		return Result;
	}

	// GVR's HUD in Arcade Career races with PCFNGs = 1
	static bool ShouldUsePC(const PackagePair& Pair)
	{
		if (PCFNGsMode == PCFNGS_ALWAYS) return true;
		return !(ArcadeCareer::IsRaceActive() && !_strnicmp(Pair.BaseName.c_str(), "HUD_", 4));
	}

	static void ApplyPair(PackagePair& Pair)
	{
		bool UsePC = Pair.PCChunk && ShouldUsePC(Pair);

		if (char* Name = Pair.PCChunk ? GetName(Pair.PCChunk) : nullptr)
			strcpy(Name, UsePC ? Pair.BaseName.c_str() : WithSuffix(Pair.BaseName, "_PC").c_str()); // Fits: the buffer held <name>_PC.fng

		if (Pair.GVRChunk)
		{
			if (char* Name = GetName(Pair.GVRChunk))
			{
				// GVR's name, or ".fng" -> ".gvr" (same length)
				strcpy(Name, Pair.GVRName.c_str());
				size_t Length = strlen(Name);
				if (UsePC && Length >= 4 && !_stricmp(Name + Length - 4, ".fng")) memcpy(Name + Length - 4, ".gvr", 4);
				else if (UsePC && Length) Name[Length - 1] = '~';
			}
			else if (Pair.GVRChunk[0] == BCHUNK_FENG_COMPRESSED_PACKAGE)
				Pair.GVRChunk[2] = UsePC ? FEHashUpper(WithSuffix(Pair.BaseName, "_GVR").c_str()) : Pair.GVRNameHash;
		}

		if (UsePC != Pair.PCActive) DebugLog("PCFNGs: %s uses the %s package", Pair.BaseName.c_str(), UsePC ? "PC" : "GVR");
		Pair.PCActive = UsePC;
	}

	static void AddGVRChunk(PackagePair& Pair, DWORD* Chunk)
	{
		if (Pair.GVRChunk == Chunk) return;
		Pair.GVRChunk = Chunk;
		if (char* Name = GetName(Chunk)) Pair.GVRName = Name;
		else Pair.GVRNameHash = Chunk[2];
		ReadGVRObjectTypes(Chunk, Pair.BaseName.c_str());
	}

	// GVR's package, loaded before the PC one
	static void FindLoadedGVRChunk(PackagePair& Pair, Hash NameHash)
	{
		BYTE* Manager = *(BYTE**)_FEPackageManager_mInstance;
		if (!Manager) return;
		DWORD* Head = (DWORD*)(Manager + FEPACKAGEMANAGER_SCREENLIST);
		for (DWORD* Node = (DWORD*)Head[0]; Node && Node != Head; Node = (DWORD*)Node[0])
		{
			BYTE* PackageData = (BYTE*)Node - FEPACKAGEDATA_NODE;
			DWORD* Chunk = *(DWORD**)(PackageData + FEPACKAGEDATA_CHUNK);
			if (Chunk != Pair.PCChunk && (Hash)FEPackageData_GetNameHash(PackageData) == NameHash) AddGVRChunk(Pair, Chunk);
		}
	}

	static void OnPackageLoading(DWORD* Chunk)
	{
		char* Name = GetName(Chunk);
		if (Name)
		{
			// <name>_PC.fng: takes <name>.fng
			char* Suffix = nullptr;
			for (char* p = Name; (p = strchr(p, '_')) != nullptr; p++)
				if (!_strnicmp(p, "_PC", 3) && (p[3] == 0 || p[3] == '.')) Suffix = p;
			if (Suffix)
			{
				std::string BaseName = std::string(Name, Suffix) + (Suffix + 3);
				Hash NameHash = FEHashUpper(BaseName.c_str());
				PackagePair& Pair = Pairs[NameHash];
				Pair.BaseName = BaseName;
				Pair.PCChunk = Chunk;
				Pair.PCActive = false;
				DebugLog("PCFNGs: loaded PC package %s", BaseName.c_str());
				FindLoadedGVRChunk(Pair, NameHash);
				ApplyPair(Pair);
				return;
			}
		}

		// GVR's package of a screen with a PC package
		Hash NameHash = Name ? FEHashUpper(Name) : Chunk[0] == BCHUNK_FENG_COMPRESSED_PACKAGE ? (Hash)Chunk[2] : 0;
		auto Pair = Pairs.find(NameHash);
		if (Pair == Pairs.end()) return;
		AddGVRChunk(Pair->second, Chunk);
		ApplyPair(Pair->second);
	}

	static void OnPackageUnloading(DWORD* Chunk)
	{
		for (auto& [NameHash, Pair] : Pairs)
		{
			if (Pair.PCChunk == Chunk)
			{
				Pair.PCChunk = nullptr;
				Pair.PCActive = false;
			}
			if (Pair.GVRChunk == Chunk) Pair.GVRChunk = nullptr;
		}
	}
}

bool PCFNGs_IsPCPackage(FEPackage* Package)
{
	if (!Package) return false;
	auto Pair = PCFNGs::Pairs.find(Package->nameHash);
	return Pair != PCFNGs::Pairs.end() && Pair->second.PCActive;
}

bool PCFNGs_IsPCHUD()
{
	return PCFNGs_IsPCPackage((FEPackage*)FEngFindPackage("HUD_SingleRace.fng"));
}

// The results screen goes with the HUD: PCFNGs = 1 keeps GVR's card in Arcade Career races
bool PCFNGs_IsPCResults()
{
	if (!PCFNGsEnabled || (PCFNGsMode != PCFNGS_ALWAYS && ArcadeCareer::IsRaceActive())) return false;
	auto Pair = PCFNGs::Pairs.find(FEHashUpper("FePostRaceResults.fng"));
	return Pair != PCFNGs::Pairs.end() && Pair->second.PCActive;
}

// While HUD_SingleRace.fng is loaded, the pair says which package answers to it;
// before that (front end), PCFNGs = 1 gives GVR's HUD only in Arcade Career races, and the PC package is expected in the game files.
bool PCFNGs_IsGVRHUD()
{
	if (!PCFNGsEnabled) return true;
	auto Pair = PCFNGs::Pairs.find(FEHashUpper("HUD_SingleRace.fng"));
	if (Pair != PCFNGs::Pairs.end() && Pair->second.PCChunk) return !PCFNGs::ShouldUsePC(Pair->second);
	return PCFNGsMode != PCFNGS_ALWAYS && ArcadeCareer::IsRaceActive();
}

// Arcade Career's race rules changed (a race picked, or back to the main game): GVR's or the PC HUD for the next race
void PCFNGs_ApplyPackageChoice()
{
	if (!PCFNGsEnabled) return;
	for (auto& [NameHash, Pair] : PCFNGs::Pairs) PCFNGs::ApplyPair(Pair);
}


// 0x9D5F68 (bChunk loader list): FEng packages
int __cdecl LoaderFEngPackage_Hook(DWORD* Chunk)
{
	if (Chunk[0] == BCHUNK_FENG_PACKAGE || Chunk[0] == BCHUNK_FENG_COMPRESSED_PACKAGE) PCFNGs::OnPackageLoading(Chunk);
	return LoaderFEngPackage(Chunk);
}

// 0x9D5FC8 (bChunk unloader list): FEng packages
int __cdecl UnloaderFEngPackage_Hook(DWORD* Chunk)
{
	if (Chunk[0] == BCHUNK_FENG_PACKAGE || Chunk[0] == BCHUNK_FENG_COMPRESSED_PACKAGE) PCFNGs::OnPackageUnloading(Chunk);
	return UnloaderFEngPackage(Chunk);
}
