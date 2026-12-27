#pragma once

#include "InGameFunctions.h"
#include "Defines.h"

struct AttribCollection;
struct AttribInstance;

inline DWORD*(__thiscall* Attrib_Database_GetClass)(void* Database, Hash ClassKey) = (DWORD*(__thiscall*)(void*, Hash))ADDR(0x44F2C0);
inline Hash(__thiscall* Attrib_Class_GetFirstCollection)(DWORD* Class) = (Hash(__thiscall*)(DWORD*))ADDR(0x44F130);
inline Hash(__thiscall* Attrib_Class_GetNextCollection)(DWORD* Class, Hash CollectionKey) = (Hash(__thiscall*)(DWORD*, Hash))ADDR(0x44F150);
inline AttribCollection*(*Attrib_FindCollection)(Hash ClassKey, Hash CollectionKey) = (AttribCollection*(*)(Hash, Hash))ADDR(0x44F620);
inline void*(__thiscall* Attrib_Instance_Instance)(AttribInstance* Instance, const AttribCollection* Collection, void* MsgPort) = (void*(__thiscall*)(AttribInstance*, const AttribCollection*, void*))ADDR(0x44D5E0);
inline void(__thiscall* Attrib_Instance_dtInstance)(AttribInstance* Instance) = (void(__thiscall*)(AttribInstance*))ADDR(0x4525A0);
inline void*(__thiscall* Attrib_Instance_GetAttributePointer)(AttribInstance* Instance, Hash AttribKey, int Index) = (void*(__thiscall*)(AttribInstance*, Hash, int))ADDR(0x44E570);
inline void*(*Attrib_DefaultDataArea)(int Size) = (void*(*)(int))ADDR(0x62A6C0);
inline Hash(__thiscall* Attrib_Instance_GetCollectionKey)(AttribInstance* Instance) = (Hash(__thiscall*)(AttribInstance*))ADDR(0x44D680);

// PS3 symbols, same layout on PC and Arcade
struct AttribCollection // Attrib::Collection
{
	BYTE mTable[0xC]; // Attrib::HashMap
	AttribCollection* mParent;
	Hash mKey;
	void* mClass; // Attrib::Class*
	void* mLayout;
	void* mSource; // Attrib::Vault*
};

struct AttribRefSpec // Attrib::RefSpec
{
	Hash mClassKey;
	Hash mCollectionKey;
	AttribCollection* mCollectionPtr;
};

static_assert(sizeof(AttribCollection) == 0x20);

// Attrib::Instance (PS3 symbols)
struct AttribInstance
{
	AttribCollection* Collection;
	BYTE* LayoutPtr;
	DWORD* MsgPort;
	DWORD Flags;

	AttribInstance(Hash ClassKey, Hash CollectionKey)
	{
		Attrib_Instance_Instance(this, Attrib_FindCollection(ClassKey, CollectionKey), 0);
		if (!LayoutPtr) LayoutPtr = (BYTE*)Attrib_DefaultDataArea(4);
	}

	AttribInstance(const AttribCollection* Collection) // Collection may be null, then LayoutPtr is a 4 byte default area
	{
		Attrib_Instance_Instance(this, Collection, 0);
		if (!LayoutPtr) LayoutPtr = (BYTE*)Attrib_DefaultDataArea(4);
	}

	~AttribInstance()
	{
		Attrib_Instance_dtInstance(this);
	}

	Hash GetParentKey()
	{
		if (!Collection || !Collection->mParent) return 0;
		return Collection->mParent->mKey;
	}

	template <typename T> T* Layout() { return (T*)LayoutPtr; }

	template <typename T> T Get(Hash AttribKey, T Default)
	{
		T* p = (T*)Attrib_Instance_GetAttributePointer(this, AttribKey, 0);
		return p ? *p : Default;
	}

	void* GetPtr(Hash AttribKey)
	{
		return Attrib_Instance_GetAttributePointer(this, AttribKey, 0);
	}
};

// Attrib hashes
#define ATTRIB_CLASS_FRONTEND 0x85885722

#define ATTRIB_CLASS_PVEHICLE 0x4A97EC8F

#define ATTRIB_FRONTEND_UNLOCKTYPE 0xB216255A           // 0 = bonus, 1 = preset, 2 = ?, 3 = don't add
#define ATTRIB_FRONTEND_PRESETHASH 0x9604791E
#define ATTRIB_FRONTEND_PVEHICLE 0xB14385D8             // RefSpec
#define ATTRIB_PVEHICLE_SHOWINFE 0xF099B6AC

#define ATTRIB_POSITION 0x9F743A0E // Position (GTrigger::GTrigger 0x5ED0A8)
#define ATTRIB_OPENWORLDSPEEDTRAP 0x1BB16F14 // OpenWorldSpeedTrap

#define ATTRIB_TARGETACTIVITY 0x277566F3 // TargetActivity

inline Hash(*Attrib_StringHash32)(const char* String) = (Hash(*)(const char*))ADDR(0x44E4E0);

#define ATTRIB_ICON_CAREER_BIN 0x6CE23062 // GTrigger::GTrigger shows the icon when it's > 0 and DAL_CAREER_BIN <= it (0x5ED51D)

#define ATTRIB_PREMISES_TRIGGER 0xD5DFD829 // GCareerPremises: its trigger's collection key (PC 0x62F840)

// Attrib
#define _Attrib_Database ADDR(0x9F8224)     // Attrib::Database* (Attrib::Database::sThis)
