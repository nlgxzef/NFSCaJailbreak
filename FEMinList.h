#pragma once

struct FEMinNode
{
	void* vtable;
	FEMinNode* next;
	FEMinNode* prev;
};

struct FEMinList
{
	void* vtable;
	unsigned int numElements;
	FEMinNode* head;
	FEMinNode* tail;
};

inline void(__thiscall* FEMinList_AddNode)(FEMinList* List, FEMinNode* After, FEMinNode* Node) = (void(__thiscall*)(FEMinList*, FEMinNode*, FEMinNode*))ADDR(0x58F8A0);
static_assert(sizeof(FEMinList) == 0x10);
static_assert(sizeof(FEMinNode) == 0xC);
