#include "stdafx.h"
#include "UcapSpeech.h"
#include "EAXS_StreamManager.h"

// PC (sub_781C70): Stream for ucap speech, GVR removed it
void __fastcall UcapSpeech_Init_Hook(DWORD* UcapSpeech, void*, int Arg)
{
	if (*(int*)_gSoundEnableFlags & 0x80) UcapSpeech[11] = (DWORD)EAXS_StreamManager_GetStream(*(void**)_EAXS_StreamManager, 3);
	hb_UcapSpeech_Init.fun(UcapSpeech, Arg);
}
