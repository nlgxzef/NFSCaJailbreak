#pragma once

inline float(__cdecl* Sim_GetSpeed)() = (float(__cdecl*)())ADDR(0x700660); // Sim::GetSpeed, the simulation's time scale (PC 0x75CF40)

inline int(__cdecl* Sim_GetUserMode)() = (int(__cdecl*)())ADDR(0x700690); // 0 = single player
