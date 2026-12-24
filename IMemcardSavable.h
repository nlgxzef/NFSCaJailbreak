#pragma once

#include "Defines.h"

// PS3 symbols, Arcade layout
struct IMemcardSavable
{
	void* vtable;
	BYTE Node[8]; // bTNode<IMemcardSavable>
	Hash mNameHash;
};
static_assert(sizeof(IMemcardSavable) == 0x10);
