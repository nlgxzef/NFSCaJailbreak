#include "stdafx.h"
#include "FEObject.h"
#include "DebugLog.h"
#include <algorithm>
#include <string>

FEKeyTrack* FindFEScriptPositionTrack(FEScript* Script)
{
	FEKeyTrack* Track = Script->pTracks;
	for (unsigned int i = 0; Track && i < Script->TrackCount; i++, Track++)
	{
		if (Track->LongOffset == FETRACK_POSITION) return Track;
	}
	return NULL;
}

// X of the object's INIT script position, where the widescreen scripts move it from
bool GetFEObjectInitX(FEObject* Object, float* X)
{
	FELIST_FOR(Object->Scripts, FEScript, Script)
	{
		if (Script->ID != FESCRIPT_INIT) continue;

		FEKeyTrack* Track = FindFEScriptPositionTrack(Script);
		if (!Track) return false;
		*X = Track->BaseKey.Val[0];
		return true;
	}
	return false;
}

FEObject* FindFEObjectByGUID(FEMinList& List, unsigned int GUID)
{
	FELIST_FOR(List, FEObject, Object)
	{
		if (Object->GUID == GUID) return Object;
		if (Object->Type == FE_Group)
		{
			FEObject* Child = FindFEObjectByGUID(((FEGroup*)Object)->Children, GUID);
			if (Child) return Child;
		}
	}
	return NULL;
}

FEObject* FindFEObjectByHash(FEMinList& List, Hash NameHash)
{
	FELIST_FOR(List, FEObject, Object)
	{
		if (Object->NameHash == NameHash) return Object;
		if (Object->Type == FE_Group)
		{
			FEObject* Child = FindFEObjectByHash(((FEGroup*)Object)->Children, NameHash);
			if (Child) return Child;
		}
	}
	return NULL;
}

// The list, the package's or a group's, the object is in
static FEMinList* FindListOfFEObject(FEMinList& List, FEObject* Target)
{
	FELIST_FOR(List, FEObject, Object)
	{
		if (Object == Target) return &List;
		if (Object->Type == FE_Group)
		{
			if (FEMinList* Found = FindListOfFEObject(((FEGroup*)Object)->Children, Target)) return Found;
		}
	}
	return nullptr;
}

// The FNGs in the game's files only have the hashes of the names, so the objects of an item are recognized by these
static const char* const NumberedFEObjectSuffixes[] = { "", "_TEXT", "_TEXT_SHADOW", "_SHADOW", "_IMAGE" };

// OPTION_12_TEXT -> OPTION_13_TEXT
static void RenameFEObjectClone(FEObject* Source, FEObject* Clone, const std::string& SourceName, const std::string& CloneName)
{
	Clone->NameHash = Source->NameHash;
	if (Source->pName && !_strnicmp(Source->pName, SourceName.c_str(), SourceName.size()))
	{
		FEObject_SetName(Clone, (CloneName + (Source->pName + SourceName.size())).c_str());
		return;
	}
	for (const char* Suffix : NumberedFEObjectSuffixes)
	{
		if (Source->NameHash != FEHashUpper((SourceName + Suffix).c_str())) continue;
		Clone->NameHash = FEHashUpper((CloneName + Suffix).c_str());
		return;
	}
	DebugLog("FEObject: %08X in %s has an unknown name, its clone for %s keeps it", Source->NameHash, SourceName.c_str(), CloneName.c_str());
}

// What the package's loading does for its own objects. Clone is a copy of Source (its children are in the same order).
static void RegisterFEObjectClone(FEPackage* Package, FEObject* Source, FEObject* Clone, const std::string& SourceName, const std::string& CloneName)
{
	RenameFEObjectClone(Source, Clone, SourceName, CloneName);

	for (unsigned int i = 0; i < Package->NumMsgTargets; i++)
	{
		FEMsgTargetList& Targets = Package->pMsgTargets[i];
		for (unsigned int j = 0; j < Targets.Count; j++)
		{
			if (Targets.pTargets[j] != Source) continue;
			if (Targets.Count == Targets.Alloc) FEMsgTargetList_Allocate(&Targets, Targets.Alloc + 1);
			Targets.pTargets[Targets.Count++] = Clone;
			break;
		}
	}

	FEButtonMap& Buttons = Package->ButtonMap;
	if (std::find(Buttons.pList, Buttons.pList + Buttons.Count, Source) != Buttons.pList + Buttons.Count)
	{
		FEObject** List = (FEObject**)GameMalloc((Buttons.Count + 1) * sizeof(FEObject*));
		std::copy(Buttons.pList, Buttons.pList + Buttons.Count, List);
		List[Buttons.Count++] = Clone;
		GameFree(Buttons.pList);
		Buttons.pList = List;
	}

	if (Source->Type != FE_Group) return;
	FEObject* CloneChild = (FEObject*)((FEGroup*)Clone)->Children.head;
	FELIST_FOR(((FEGroup*)Source)->Children, FEObject, Child)
	{
		if (!CloneChild) break;
		RegisterFEObjectClone(Package, Child, CloneChild, SourceName, CloneName);
		CloneChild = (FEObject*)CloneChild->next;
	}
}

// Menus look for their items' objects by number (OPTION_1, OPTION_2...) and leave out the items without one. The last object the package has is cloned
// for the missing numbers, next to it in its group.
int CloneNumberedFEObjects(const char* PackageName, const char* Prefix, int Count)
{
	FEPackage* Package = PackageName ? (FEPackage*)FEngFindPackage(PackageName) : nullptr;
	if (!Package) return 0;

	FEObject* Source = nullptr;
	std::string SourceName;
	int Number = 1;
	for (; Number <= Count; Number++)
	{
		std::string Name = Prefix + std::to_string(Number);
		FEObject* Object = FindFEObjectByHash(Package->Objects, FEHashUpper(Name.c_str()));
		if (!Object) break;
		Source = Object;
		SourceName = Name;
	}
	if (Number > Count) return Count;
	FEMinList* List = Source ? FindListOfFEObject(Package->Objects, Source) : nullptr;
	if (!List) return 0;

	int First = Number;
	for (; Number <= Count; Number++)
	{
		FEObject* Clone = (*(FEObject*(__thiscall**)(FEObject*, bool))(*(DWORD*)Source + FEOBJECT_VTABLE_CLONE * 4))(Source, false);
		if (!Clone) break;

		Clone->next = nullptr;
		Clone->prev = List->tail;
		List->tail->next = Clone; // Not empty, Source is in it
		List->tail = Clone;
		List->numElements++;
		std::string CloneName = Prefix + std::to_string(Number);
		RegisterFEObjectClone(Package, Source, Clone, SourceName, CloneName);
		if (FindFEObjectByHash(Package->Objects, FEHashUpper(CloneName.c_str())) != Clone)
		{
			DebugLog("FEObject: %s: %s can't be found after cloning", PackageName, CloneName.c_str());
			break;
		}
	}
	FEPackage_BuildMouseObjectStateList(Package);
	DebugLog("FEObject: %s: %s%d to %s%d cloned from %s", PackageName, Prefix, First, Prefix, Number - 1, SourceName.c_str());
	return Number - 1;
}

bool GetFEObjectPackagePosition(FEMinList& List, FEObject* Target, float* X, float* Y)
{
	FELIST_FOR(List, FEObject, Object)
	{
		if (Object == Target)
		{
			*X = Object->pData->Pos.x;
			*Y = Object->pData->Pos.y;
			return true;
		}
		if (Object->Type == FE_Group && GetFEObjectPackagePosition(((FEGroup*)Object)->Children, Target, X, Y))
		{
			FEObjData* Group = Object->pData; // A group's size is its scale
			*X = Group->Pos.x + *X * (Group->Size.x ? Group->Size.x : 1.0f);
			*Y = Group->Pos.y + *Y * (Group->Size.y ? Group->Size.y : 1.0f);
			return true;
		}
	}
	return false;
}

void MoveFEObjectX(FEObject* Object, float Amount)
{
	if (Object) Object->pData->Pos.x += Amount;
}

void MoveFEObjectY(FEObject* Object, float Amount)
{
	if (!Object || !Object->pData) return;
	Object->pData->Pos.y += Amount;
	FELIST_FOR(Object->Scripts, FEScript, Script)
	{
		FEKeyTrack* Track = FindFEScriptPositionTrack(Script);
		if (Track) Track->BaseKey.Val[1] += Amount; // Delta keys are relative to it
	}
}

// Grow the string's text buffer to fit Length characters. Only raising the capacity makes the game write past the buffer.
void SetFEStringBufferLength(FEString* String, int Length)
{
	if (String && String->Type == FE_String && String->string.mulBufferLength < (unsigned int)Length) FEWideString_Reserve(&String->string, Length);
}

FEString* FindFEStringByLabel(FEMinList& List, Hash Label)
{
	FELIST_FOR(List, FEObject, Object)
	{
		if (Object->Type == FE_String && ((FEString*)Object)->LabelHash == Label) return (FEString*)Object;
		if (Object->Type == FE_Group)
		{
			FEString* Child = FindFEStringByLabel(((FEGroup*)Object)->Children, Label);
			if (Child) return Child;
		}
	}
	return NULL;
}
