#include "stdafx.h"
#include "AIActionRaceBase.h"
#include "InGameFunctions.h"

// 0x40EA7C, 0x40EB0D (GetSpeedLimit calls in AIActionRaceBase::GetPotentialSpeedForSkill)
static float __cdecl GetSpeedLimit_NoCurvature(float /*Curvature*/, float MinSpeed, float Scale, float MaxSpeed)
{
	return GetSpeedLimit(0.0f, MinSpeed, Scale, MaxSpeed);
}

void AIActionRaceBase_NoCurveBraking_Install()
{
	injector::MakeCALL(_AIActionRaceBase_GetPotentialSpeedForSkill_GetSpeedLimit1, GetSpeedLimit_NoCurvature, true);
	injector::MakeCALL(_AIActionRaceBase_GetPotentialSpeedForSkill_GetSpeedLimit2, GetSpeedLimit_NoCurvature, true);
}
