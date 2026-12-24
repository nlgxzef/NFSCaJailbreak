#pragma once

#include "Defines.h"
#include "FEObject.h"
#include "FEString.h"

struct FEWidget
{
	void* vtable;
	BYTE Node[8]; // bTNode<FEWidget>
	Hash m_nTitleHash;
	bool bSlider;
	const char* m_pPackageName;
	FEObject* m_pTitle;
	FEObject* m_pData; // Value text
	FEString* m_pDataString;
	FEObject* m_pDataBackground; // FEImage*
	FEObject* m_pLeftArrow;
	FEObject* m_pRightArrow;
	FEObject* m_pSliderBase; // FEImage*
	FEObject* m_pSliderFillbar; // FEImage*
	FEObject* m_pSliderFillbarEnd; // FEImage*
	FEObject* m_pBlinker; // FEImage*
	FEObject* m_pSliderPercentage;
	char m_szSliderPrefix[32];
	bool bEnabled;
	bool bHidden;
	unsigned int nDesc;
};

#define FEWIDGET_VTABLE_DESTRUCTOR 0 // Scalar deleting destructor
#define FEWIDGET_VTABLE_ENABLE 9 // Enable(bool): bEnabled = value
#define FEWIDGET_VTABLE_DISABLE 10 // bEnabled = false
#define FEWIDGET_VTABLE_DRAW 11 // Title and value enabled or greyed out, slider arrows
static_assert(offsetof(FEWidget, m_pData) == 0x1C);
static_assert(sizeof(FEWidget) == 0x6C);
