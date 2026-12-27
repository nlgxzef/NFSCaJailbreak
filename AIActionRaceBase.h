#pragma once

// --- AI racers don't brake for the curvature of their path ([Fixes] NoCurveBraking) ---
// AIActionRaceBase::GetPotentialSpeedForSkill (0x40E5E0, PC: 0x416A60, same code) limits the racers' target speed with GetSpeedLimit
// (0x405050, PC: 0x408C80) by the curvature of the drive nav's cookie trail (0x77DBA0, PC: 0x7FB180) plus
// AIActionRaceBase::GetHeadingCurvatureModifier (0x40E4D0). On GVR the cookie trail kinks a few meters sideways inside a road segment,
// so every AI racer braked hard for curves that aren't there. Not PC behavior: PC has the same limit, its trail may not kink (being compared).
// Both GetSpeedLimit calls get a curvature of 0, so the limit is the straight road one.
#define _AIActionRaceBase_GetPotentialSpeedForSkill_GetSpeedLimit1 ADDR(0x40EA7C)
#define _AIActionRaceBase_GetPotentialSpeedForSkill_GetSpeedLimit2 ADDR(0x40EB0D)

void AIActionRaceBase_NoCurveBraking_Install();
