#include "stdafx.h"
#include "CubicCameraMover.h"
#include "Settings.h"
#include "ArcadeCareer.h"

// 0x45DD21, 0x46E0EA: PCChaseCamera 1 keeps GVR's choice in Arcade Career races, 2 lags like PC everywhere
bool __cdecl ChaseCamera_UseScriptIntroNIS_Hook()
{
	if (PCChaseCamera == PCCAMERA_ALWAYS || (PCChaseCamera == PCCAMERA_EXCEPT_ARCADECAREER && !ArcadeCareer::IsRaceActive())) return true;
	return GVR_UseScriptIntroNIS();
}
