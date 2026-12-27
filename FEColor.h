#pragma once

struct FEColor
{
	int b;
	int g;
	int r;
	int a;
};

inline FEColor*(__thiscall* FEColor_FEColor)(FEColor* Color, unsigned int ARGB) = (FEColor*(__thiscall*)(FEColor*, unsigned int))ADDR(0x591210); // (0x5EDED0)
