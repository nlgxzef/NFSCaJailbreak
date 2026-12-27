#pragma once

#include "DALIDs.h"
#include "FEObject.h"
#include "Defines.h"
#include "FEPackage.h"

// PC FNGs: FNG packages named <name>_PC.fng (PC versions of screens GVR changed, added to the game files next to GVR's)
// take the place of <name>.fng while they're loaded: every lookup by name and the screen class find the PC package.
// GVR's code looks up objects only GVR's package has (GVR_SONG_INFO etc.) and uses them without checking: those get a hidden
// stand-in object of the same type (a copy of one of the PC package's objects), which is never drawn.

#define FEPACKAGEDATA_NODE 4 // FEPackageData: list node (next, prev)
#define FEPACKAGEDATA_CHUNK 0x18 // FEPackageData: bChunk*
#define _LoaderFEngPackage_Slot ADDR(0x9D5F68) // bChunk loader list: LoaderFEngPackage (0x53BA40)
#define _UnloaderFEngPackage_Slot ADDR(0x9D5FC8) // bChunk unloader list: UnloaderFEngPackage (0x559090)
#define BCHUNK_FENG_PACKAGE 0x30203 // Uncompressed: the FEng package chunk after the bChunk header, its name at +0x28
#define BCHUNK_FENG_COMPRESSED_PACKAGE 0x30210 // Compressed: the name hash after the bChunk header
#define FENG_PACKAGE_NAME 0x28 // Name in an uncompressed package (after FEng package, PkHd and the PkHd fields)

#define FENG_TAG_OBJECT_TYPE 0x0004744F // "Ot", 4 bytes: an object's type, followed by
#define FENG_TAG_OBJECT_HASH 0x0004684F // "Oh", 4 bytes: its name hash

// Call sites of FEPackage::FindObjectByHash (0x5945A0) in FEngFindObject, FEngFindGroup and FEngFindImage
#define FENGFINDOBJECT_FINDOBJECTBYHASH ADDR(0x5495BF)
#define FENGFINDGROUP_FINDOBJECTBYHASH ADDR(0x5495EF)
#define FENGFINDIMAGE_FINDOBJECTBYHASH ADDR(0x54974F)

bool PCFNGs_IsPCPackage(FEPackage* Package); // A PC package took the place of GVR's under this name
bool PCFNGs_IsPCHUD(); // HUD_SingleRace.fng is loaded and the PC package
bool PCFNGs_IsPCResults(); // FePostRaceResults.fng is the PC package, and the race doesn't use GVR's HUD and rules
bool PCFNGs_IsGVRHUD(); // GVR's HUD_SingleRace.fng is (or will be, outside races) the HUD

#define FESCRIPT_SHIFT_ON 1857813352
#define FESCRIPT_SHIFT_OFF 40601
#define FESCRIPT_SHIFT_BLINK 1641219138
#define LANGHASH_HUD_TACH_ABBREV_NEUTRAL 0xA6D7D00A
#define LANGHASH_HUD_TACH_ABBREV_REVERSE 0xDACAA42B

#define FEOBJECT_RACEINFO_HEADER 0x44EB106B // "LAP" / "COMPLETED"
#define FEOBJECT_RACEINFO_LAP 0x864ED45E // Current lap
#define FEOBJECT_RACEINFO_TOTAL 0x0F84EB22 // Lap total or percent complete
#define FEOBJECT_RACEINFO_DIVIDER 0xA390C1C2
#define LANGHASH_RACEINFO_COMPLETED 0x59BB1918
#define LANGHASH_RACEINFO_PERCENT 0x5C9D9C7A // Percent format
#define LANGHASH_RACEINFO_LAP 0x8569A51C
#define LANGHASH_RACEINFO_TYPE7 0x392A2DA7 // HUD_CHECKPOINT: event type 7's header (PS3)
#define LANGHASH_RACEINFO_TYPE8 0x4323E907 // HUD_SPEEDTRAP: event type 8's header (PS3)
#define FESCRIPT_HIDE 0x0016A259 // FEHashUpper("HIDE")
#define FEOBJECT_RACEINFO_TIME 0x30D9802E // Race time (RaceInformation ctor 0x58BF20, this[10]); GVR's update prints DAL 1008 into it: elapsed time in Arcade Career races

#define LANGHASH_SPEEDO_KMH 0x6127965B // KM/H

inline int(__thiscall* FEPackageData_GetNameHash)(void* PackageData) = (int(__thiscall*)(void*))ADDR(0x5301A0);

inline int(__cdecl* LoaderFEngPackage)(DWORD* Chunk) = (int(__cdecl*)(DWORD*))ADDR(0x53BA40);
int __cdecl LoaderFEngPackage_Hook(DWORD* Chunk);
inline int(__cdecl* UnloaderFEngPackage)(DWORD* Chunk) = (int(__cdecl*)(DWORD*))ADDR(0x559090);
int __cdecl UnloaderFEngPackage_Hook(DWORD* Chunk);
void PCFNGs_ApplyPackageChoice(); // After Arcade Career's race rules change

namespace PCFNGs
{
	FEObject* GetStandIn(FEPackage* Package, Hash NameHash);
}
