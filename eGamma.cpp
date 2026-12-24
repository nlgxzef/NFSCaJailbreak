#include "stdafx.h"
#include "eGamma.h"
#include "GlobalVariables.h"

// 0x6DDBF0 (eRenderFrame, Mouse_Update at the end of the frame)
// PC's ePlatformDisplayFrame sets the brightness option on eGamma here every frame (0x7314F5). GVR only set a fixed 0.1 once in eInitEnginePlat
// (and 0.8 for one NIS), so the brightness option did nothing.
int __fastcall eRenderFrame_MouseUpdate_Hook(void* Cursor)
{
	int Result = hb_eRenderFrame_MouseUpdate.fun(Cursor);

	eGamma* Gamma = *(eGamma**)_eGamma;
	if (Gamma)
	{
		eGamma_SetBrightness(Gamma, *(int*)_g_Brightness * BRIGHTNESS_SCALE);
		eGamma_Apply(Gamma);
	}

	return Result;
}
