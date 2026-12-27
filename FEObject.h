#pragma once

#include "InGameFunctions.h"
#include "FEColor.h"
#include "Defines.h"
#include "FEMinList.h"

// --- FEng structures (PS3 symbols, same layout on PC and Arcade) ---

struct FEVector2
{
	float x;
	float y;
};

struct FEVector3
{
	float x;
	float y;
	float z;
};

struct FEQuaternion
{
	float x;
	float y;
	float z;
	float w;
};

// Walks an FEMinList as the given node type
#define FELIST_FOR(List, Type, Node) for (Type* Node = (Type*)(List).head; Node; Node = (Type*)Node->next)

struct FENode : FEMinNode
{
	char* name;
	unsigned int nameHash;
};

// FEObject::Flags
#define FEOBJECT_FLAG_HIDDEN 0x1
#define FEOBJECT_FLAG_PC_ONLY 0x8 // Hidden on consoles (PS3 FEngHidePCObjects)
#define FEOBJECT_FLAG_CONSOLE_ONLY 0x40 // Hidden on PC and the arcade (FEngHideConsoleObjects)
#define FEOBJECT_FLAG_DIRTY 0x2400000 // Set with a change: FE::Image::SetTextureHash, FEngHideConsoleObjects
#define FEOBJECT_FLAG_10000000 0x10000000 // Cleared on hidden platform objects

enum FEObjType
{
	FE_None = 0,
	FE_Image = 1,
	FE_String = 2,
	FE_Model = 3,
	FE_List = 4,
	FE_Group = 5,
	FE_CodeList = 6,
	FE_Movie = 7,
	FE_Effect = 8,
	FE_ColoredImage = 9,
	FE_AnimImage = 10,
	FE_SimpleImage = 11,
	FE_MultiImage = 12,
	FE_UserMin = 256,
};

struct FEObjData
{
	FEColor Col;
	FEVector3 Pivot;
	FEVector3 Pos;
	FEQuaternion Rot;
	FEVector3 Size;
};

struct FEKeyNode : FEMinNode
{
	int tTime;
	float Val[4]; // FEGenericVal: float, FEVector2, FEVector3, FEQuaternion or FEColor
};

struct FERefList
{
	void* vtable;
	bool bIsReference;
	union
	{
		FEMinNode* head;
		FERefList* pRefList; // bIsReference
	};
	FEMinNode* tail;

	FERefList* Get() { return bIsReference ? pRefList : this; }
};

struct FEKeyTrack
{
	BYTE ParamType;
	BYTE ParamSize;
	BYTE InterpType;
	BYTE InterpAction;
	unsigned int Length : 24;
	unsigned int LongOffset : 8; // Offset in FEObjData / 4
	FEKeyNode BaseKey;
	FERefList DeltaKeys;
};

#define FETRACK_POSITION (offsetof(FEObjData, Pos) / 4)

struct FEEvent
{
	Hash EventID;
	unsigned int Target; // Object GUID, or 0, -1 (the game), -4, -5, -6
	unsigned int tTime;
};

struct FEEventList
{
	int Count;
	FEEvent* pEvent;
};

struct FEScript : FEMinNode
{
	int Length;
	int CurTime;
	unsigned int Flags;
	FEScript* pChainTo;
	unsigned int TrackCount;
	FEKeyTrack* pTracks;
	FEEventList Events;
	char* pName;
	Hash ID;
};

#define FESCRIPT_INIT 0x1744B3

struct FEResponse
{
	Hash ResponseID;
	unsigned int ResponseParam; // Script hash for script responses
	unsigned int ResponseTarget; // Object GUID
};

struct FEMessageResponse : FEMinNode
{
	Hash MsgID;
	unsigned int Count;
	FEResponse* pResponseList;
};

struct FEObject : FEMinNode
{
	unsigned int GUID;
	Hash NameHash;
	char* pName;
	FEObjType Type;
	unsigned int Flags;
	WORD RenderContext;
	WORD ResourceIndex;
	unsigned int Handle;
	unsigned int UserParam;
	FEObjData* pData;
	unsigned int DataSize;
	FEMinList Responses; // FEMessageResponse
	FEMinList Scripts; // FEScript
	FEScript* pCurrentScript;
	void* Cached; // FERenderObject*
};

struct FEGroup : FEObject
{
	FEMinList Children; // FEObject
};

#define FEOBJECT_VTABLE_CLONE 1 // FEObject* Clone(bool bReference): a new GUID, a group's children are cloned too

struct FEButtonMap
{
	FEObject** pList;
	unsigned int Count;
};

struct FEObjectMouseState
{
	FEObject* pObject;
	FEVector2 Offset;
	unsigned int Flags;
};

struct FEString;

static_assert(sizeof(FEObjData) == 0x44);
static_assert(offsetof(FEObjData, Pos) == 0x1C);
static_assert(sizeof(FEKeyNode) == 0x20);
static_assert(sizeof(FERefList) == 0x10);
static_assert(sizeof(FEKeyTrack) == 0x38);
static_assert(offsetof(FEKeyTrack, BaseKey) == 0x08);
static_assert(offsetof(FEKeyTrack, DeltaKeys) == 0x28);
static_assert(sizeof(FEScript) == 0x34);
static_assert(offsetof(FEScript, TrackCount) == 0x1C);
static_assert(offsetof(FEScript, ID) == 0x30);
static_assert(sizeof(FEResponse) == 0xC);
static_assert(sizeof(FEMessageResponse) == 0x18);
static_assert(sizeof(FEObject) == 0x5C);
static_assert(offsetof(FEObject, Type) == 0x18);
static_assert(offsetof(FEObject, pData) == 0x2C);
static_assert(offsetof(FEObject, Responses) == 0x34);
static_assert(offsetof(FEObject, Scripts) == 0x44);
static_assert(sizeof(FEGroup) == 0x6C);
static_assert(sizeof(FEObjectMouseState) == 0x10);

inline void(__thiscall* FEObject_SetName)(FEObject* Object, const char* Name) = (void(__thiscall*)(FEObject*, const char*))ADDR(0x5905F0); // With its hash

// --- Widescreen HUD ---

FEKeyTrack* FindFEScriptPositionTrack(FEScript* Script);
bool GetFEObjectInitX(FEObject* Object, float* X);
FEObject* FindFEObjectByGUID(FEMinList& List, unsigned int GUID);
FEObject* FindFEObjectByHash(FEMinList& List, Hash NameHash);
int CloneNumberedFEObjects(const char* PackageName, const char* Prefix, int Count); // Makes <Prefix>1 to <Prefix><Count> exist, returns how many do
bool GetFEObjectPackagePosition(FEMinList& List, FEObject* Target, float* X, float* Y); // Position in the package: its groups' positions and scales applied
void MoveFEObjectX(FEObject* Object, float Amount);
void MoveFEObjectY(FEObject* Object, float Amount); // With its scripts' position base keys (a script sets the position from them)
#define STRING_COPYRIGHT 0xA7EBC389 // "© 2006 Electronic Arts Inc. All rights reserved." (English_Global.bin)
void SetFEStringBufferLength(FEString* String, int Length);
FEString* FindFEStringByLabel(FEMinList& List, Hash Label);

inline void(__thiscall* FEObject_SetPosition)(FEObject* Object, const FEVector3* Position, bool Relative) = (void(__thiscall*)(FEObject*, const FEVector3*, bool))ADDR(0x594240);

inline void(__cdecl* FEObject_SetVisible)(FEObject* Object, bool Visible) = (void(__cdecl*)(FEObject*, bool))ADDR(0x520AB0);

inline void(__cdecl* FEObject_SetSize)(FEObject* Object, float X, float Y) = (void(__cdecl*)(FEObject*, float, float))ADDR(0x520F90); // FE::Object::SetSize (PC 0x570A90)

inline void(__cdecl* FEObject_SetColorValue)(FEObject* Object, unsigned int Color) = (void(__cdecl*)(FEObject*, unsigned int))ADDR(0x521090); // (0x570C90)
inline void(__cdecl* FEObject_SetRotationZ)(FEObject* Object, float Angle) = (void(__cdecl*)(FEObject*, float))ADDR(0x520B70); // (0x5705A0)

inline void(__cdecl* FEObject_SetScript)(FEObject* Object, Hash Script, bool Start) = (void(__cdecl*)(FEObject*, Hash, bool))ADDR(0x520AE0);
inline bool(__cdecl* FEObject_IsScriptSet)(FEObject* Object, Hash Script) = (bool(__cdecl*)(FEObject*, Hash))ADDR(0x520B20);
inline void(__cdecl* FEObject_SetVisibility)(FEObject* Object, bool Visible) = (void(__cdecl*)(FEObject*, bool))ADDR(0x520AB0);

inline void(__thiscall* FEObject_SetColor)(FEObject* Object, const FEColor* Color, bool Relative) = (void(__thiscall*)(FEObject*, const FEColor*, bool))ADDR(0x594450); // (0x5F35A0)
