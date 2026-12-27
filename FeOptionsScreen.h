#pragma once

#include "InGameFunctions.h"
#include "FEOption.h"
#include "ArcadeCareer.h"
#include "Defines.h"
#include "FEObject.h"
#include "FEWidget.h"
#include "MenuScreen.h"

// Scrolling menus (PS3 symbols, checked against arcade's VectorScrollerMenu::AddOption and NotificationMessage)
struct ScrollOption
{
	void* vtable;
	BYTE Node[8]; // bTNode<ScrollOption>
	Hash ObjHash;
	FEObject* FEngObject;
	BYTE Unknown[0x34]; // Position, colour, flags, name and description hashes, scroll type
};

struct WidgetOption : ScrollOption
{
	FEWidget* m_pWidget;
	FEObject* m_pSliderPercentage;
};

static_assert(sizeof(WidgetOption) == 0x50); // FeOptionsScreen::AddOption allocates 0x50

struct VectorScroller
{
	void* vtable;
	BYTE OptionsList[8]; // ScrollOptionList
	ScrollOption* pCurrentNode; // The highlighted option
	ScrollOption* pPrevSelectedNode;
};

// PC only (no PS3 symbols, PS3's options screen is FeOptionsMain)
struct FeOptionsScreen
{
	MenuScreen Menu; // PS3: WidgetScrollerMenu (VectorScrollerMenu, 0x164 bytes) from here
	VectorScroller Options;
	BYTE VectorScrollerMenu[0x164 - 0x28 - sizeof(VectorScroller)];
	int NumOptions; // Counter for the OPTION_%d names
};

static_assert(offsetof(FeOptionsScreen, Options.pCurrentNode) == 0x34);
static_assert(offsetof(FeOptionsScreen, NumOptions) == 0x164);

inline void(__thiscall* FeOptionsScreen_AddDalOption)(FeOptionsScreen* OptionsScreen, int ValueID) = (void(__thiscall*)(FeOptionsScreen*, int))ADDR(0x568370);
inline ScrollOption*(__thiscall* FeOptionsScreen_AddOption)(FeOptionsScreen* OptionsScreen, Hash OptionName, FEWidget* Option) = (ScrollOption*(__thiscall*)(FeOptionsScreen*, Hash, FEWidget*))ADDR(0x564640); // Returns the WidgetOption

void AddFloatDalOption(FeOptionsScreen* OptionsScreen, int ValueID, const char* LabelKey, float Min, float Max, float Step);
FEFloatOption* AddFloatDalOption(FeOptionsScreen* OptionsScreen, int ValueID, Hash* Label, float Min, float Max, float Step, ScrollOption** Scroll); // Label must stay valid
void AddListDalOption(FeOptionsScreen* OptionsScreen, int ValueID, const char* LabelKey, const char* const* ValueKeys, int ValueCount);
void AddListDalOptionHashes(FeOptionsScreen* OptionsScreen, int ValueID, const char* LabelKey, const Hash* Values, int ValueCount); // Values: language hashes (game or custom strings)
