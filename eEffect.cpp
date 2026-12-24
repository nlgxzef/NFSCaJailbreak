#include "stdafx.h"
#include "eViewPlatInfo.h"
#include "Settings.h"
#include "RvmPip.h"
#include "HDReflections.h"
#include "eEffect.h"

// 0x6DD9DA (eRenderFrame, the headlight textures and positions of each effect): also the headlight colours, like PS3's eEffect::SetTransform
void __fastcall eEffect_SetHeadlightParams_Hook(void* Effect, void*)
{
	hb_eEffect_SetHeadlightParams.fun(Effect);

	void* D3DXEffect = *(void**)((BYTE*)Effect + EEFFECT_D3DX_EFFECT);
	if (!D3DXEffect) return;
	const int Params[2] = { EFFECTPARAM_HEADLIGHT1_COLOUR, EFFECTPARAM_HEADLIGHT2_COLOUR };
	for (int i = 0; i < 2; i++)
	{
		void* Handle = *(void**)((BYTE*)Effect + EEFFECT_PARAMS + Params[i] * EEFFECT_PARAM_SIZE);
		if (!Handle) continue;
		auto SetVector = (HRESULT(__stdcall*)(void*, void*, const float*))((*(void***)D3DXEffect)[ID3DXEFFECT_SETVECTOR]); // ID3DXEffect::SetVector
		SetVector(D3DXEffect, Handle, HeadlightColours[i]);
	}
}
