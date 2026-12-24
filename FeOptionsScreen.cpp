#include "stdafx.h"
#include "FeOptionsScreen.h"
#include "CustomStrings.h"

// Same as FeOptionsScreen::AddDalOption's float options (volume sliders), it has no case for these
void AddFloatDalOption(FeOptionsScreen* OptionsScreen, int ValueID, const char* LabelKey, float Min, float Max, float Step)
{
	static Hash Labels[8];
	static int LabelCount = 0;

	Hash OptionName = bStringHashf("OPTION_%d", ++OptionsScreen->NumOptions);

	FEFloatOption* Option = (FEFloatOption*)GameMalloc(sizeof(FEFloatOption));
	if (!Option) return;

	Hash* Label = &Labels[LabelCount++ % 8];
	*Label = GetCustomStringHash(LabelKey);
	Option = FEFloatOption_Constructor(Option, Label, ValueID, Min, Max, Step, 1);
	if (Option) FeOptionsScreen_AddOption(OptionsScreen, OptionName, (FEWidget*)Option);
}

// The same with the game's own label
FEFloatOption* AddFloatDalOption(FeOptionsScreen* OptionsScreen, int ValueID, Hash* Label, float Min, float Max, float Step, ScrollOption** Scroll)
{
	*Scroll = nullptr;
	Hash OptionName = bStringHashf("OPTION_%d", ++OptionsScreen->NumOptions);

	FEFloatOption* Option = (FEFloatOption*)GameMalloc(sizeof(FEFloatOption));
	if (!Option) return nullptr;

	Option = FEFloatOption_Constructor(Option, Label, ValueID, Min, Max, Step, 1);
	if (Option) *Scroll = FeOptionsScreen_AddOption(OptionsScreen, OptionName, (FEWidget*)Option);
	return Option;
}

// Same as FeOptionsScreen::AddDalOption's list options (5 values)
void AddListDalOption(FeOptionsScreen* OptionsScreen, int ValueID, const char* LabelKey, const char* const* ValueKeys, int ValueCount)
{
	Hash Values[FELISTOPTION_VALUE_COUNT];
	for (int i = 0; i < FELISTOPTION_VALUE_COUNT; i++) Values[i] = i < ValueCount ? GetCustomStringHash(ValueKeys[i]) : FELISTOPTION_NO_VALUE;
	AddListDalOptionHashes(OptionsScreen, ValueID, LabelKey, Values, ValueCount);
}

void AddListDalOptionHashes(FeOptionsScreen* OptionsScreen, int ValueID, const char* LabelKey, const Hash* ValueHashes, int ValueCount)
{
	static Hash Labels[8];
	static int LabelCount = 0;

	Hash OptionName = bStringHashf("OPTION_%d", ++OptionsScreen->NumOptions);

	FEListOption* Option = (FEListOption*)GameMalloc(sizeof(FEListOption));
	if (!Option) return;

	Hash Values[FELISTOPTION_VALUE_COUNT];
	for (int i = 0; i < FELISTOPTION_VALUE_COUNT; i++) Values[i] = i < ValueCount && ValueHashes ? ValueHashes[i] : FELISTOPTION_NO_VALUE;

	Hash* Label = &Labels[LabelCount++ % 8];
	*Label = GetCustomStringHash(LabelKey);
	if (!*Label) *Label = FEHashUpper(LabelKey); // The game's own string
	Option = FEListOption_Constructor(Option, Label, ValueID, Values[0], Values[1], Values[2], Values[3], Values[4]);
	if (Option) FeOptionsScreen_AddOption(OptionsScreen, OptionName, (FEWidget*)Option);
}
