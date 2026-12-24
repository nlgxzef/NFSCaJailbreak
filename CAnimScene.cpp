#include "stdafx.h"
#include "ScreenPrintf.h"
#include "Settings.h"
#include "GlobalVariables.h"
#include "WidescreenHUD.h"
#include "Interfaces.h"
#include "GRaceStatus.h"
#include "DebugLog.h"
#include "Attrib.h"
#include "CameraMover.h"
#include "CAnimScene.h"

// CAnimScene::UpdateTime calls: PS3 prints the NIS time, scene, camera track and description while it plays
int __fastcall CAnimScene_UpdateTime_Hook(void* AnimScene, void*, float TimeStep)
{
	if (DoScreenPrintf && ScreenPrintfNIS && VCall<bool>(AnimScene, ANIMSCENE_IS_PLAYING))
	{
		BYTE* Scene = (BYTE*)AnimScene;
		float Time = *(float*)(Scene + ANIMSCENE_TIME_ELAPSED);
		_snprintf_s(NISText.Time, _TRUNCATE, "NIS Time %3.1f sec - Frame %3.1f", Time, Time * 30.0f);

		char Name[128] = "";
		void* AnimDirectory = *(void**)_TheAnimDirectory;
		if (AnimDirectory) AnimDirectory_GetSceneName(AnimDirectory, VCall<unsigned int>(AnimScene, ANIMSCENE_GET_SCENE_HASH), Name);
		_snprintf_s(NISText.Scene, _TRUNCATE, "NIS Scene: %s", Name);
		_snprintf_s(NISText.CameraTrack, _TRUNCATE, "NIS CameraTrack: %d", *(int*)(Scene + ANIMSCENE_CAMERA_TRACK_NUMBER));

		const char* Description = "";
		BYTE* SceneData = *(BYTE**)(Scene + ANIMSCENE_SCENE_DATA);
		BYTE* Header = SceneData ? *(BYTE**)(SceneData + 0x10) : nullptr;
		if (Header && *(const char**)(Header + 0x18)) Description = *(const char**)(Header + 0x18);
		_snprintf_s(NISText.Description, _TRUNCATE, "NIS Description: %s", Description);
		NISText.Ticker = bGetTicker();
	}
	return hb_CAnimScene_UpdateTime.fun(AnimScene, TimeStep);
}
