#pragma once

#include "InGameFunctions.h"
#include "Settings.h"
#include "FEObject.h"
#include "Defines.h"
#include "FEString.h"
#include "FEWidget.h"

// PS3 symbols, same layout on PC and Arcade
struct cSlider
{
	void* vtable;
	FEObject* pBase; // FEImage*
	FEObject* pFillBar; // FEImage*
	FEObject* pFillBarEnd; // FEImage*
	FEObject* pHandle;
	FEObject* pLeftCap; // FEImage*
	FEObject* pRightCap; // FEImage*
	FEString* pValue;
	float fMaxValue;
	float fMinValue;
	float fPrevValue;
	float fCurValue;
	float fDesiredValue;
	float fIncrement;
	float fRange;
	float fInnerOffset;
};

struct FEToggleWidget : FEWidget
{
	Hash EnableScript;
	Hash DisableScript;
};

struct FESliderWidget : FEToggleWidget
{
	bool mDidWidgetValueChange;
	cSlider Slider;
};

// PC only (no PS3 symbols): options bound to a DAL value
#define FELISTOPTION_VALUE_COUNT 5
#define FELISTOPTION_NO_VALUE 0x881F8EFA // Unused value slot

struct FEListOption : FEToggleWidget
{
	int ValueID; // DAL value ID
	Hash Values[FELISTOPTION_VALUE_COUNT]; // Language hashes
};

struct FEFloatOption : FESliderWidget
{
	int ValueID; // DAL value ID
};

static_assert(sizeof(cSlider) == 0x40);
static_assert(offsetof(cSlider, fMaxValue) == 0x20);
static_assert(offsetof(cSlider, fCurValue) == 0x2C);
static_assert(sizeof(FEToggleWidget) == 0x74);
static_assert(offsetof(FESliderWidget, Slider) == 0x78);
static_assert(sizeof(FESliderWidget) == 0xB8);
static_assert(sizeof(FEListOption) == 0x8C);
static_assert(sizeof(FEFloatOption) == 0xBC);

// FEFloatOption vtable (FEWidget virtuals, PC/Arcade order)
#define _FEFloatOption_vtable ADDR(0x8BCB28)
#define FEFLOATOPTION_VTABLE_SIZE 15

inline void(__thiscall* FEListOption_UpdateText)(FEListOption* Option) = (void(__thiscall*)(FEListOption*))ADDR(0x53E9E0);
inline FEListOption*(__thiscall* FEListOption_Constructor)(FEListOption* Option, Hash* Label, int ValueID, Hash Value0, Hash Value1, Hash Value2, Hash Value3, Hash Value4) = (FEListOption*(__thiscall*)(FEListOption*, Hash*, int, Hash, Hash, Hash, Hash, Hash))ADDR(0x536060); // Up to 5 values from a DAL int
inline FEFloatOption*(__thiscall* FEFloatOption_Constructor)(FEFloatOption* Option, Hash* Label, int ValueID, float Min, float Max, float Step, int Arg6) = (FEFloatOption*(__thiscall*)(FEFloatOption*, Hash*, int, float, float, float, int))ADDR(0x535D00); // Slider bound to a DAL float

inline injector::hook_back<int(__thiscall*)(FEWidget* Option)> hb_ScreenResOption_UpdateText;
int __fastcall ScreenResOption_UpdateText_Hook(FEWidget* Option, void*);
inline injector::hook_back<int(__thiscall*)(cSlider* Slider)> hb_Slider_GetPercent;
int __fastcall Slider_GetPercent_Hook(cSlider* Slider);
extern const char* WindowModeKeys[WINDOWMODE_COUNT];
inline injector::hook_back<decltype(FEListOption_UpdateText)> hb_FEListOption_UpdateText;
void __fastcall FEListOption_UpdateText_Hook(FEListOption* Option);
