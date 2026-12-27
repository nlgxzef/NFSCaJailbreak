#pragma once

struct FEWideString
{
	wchar_t* mpsString;
	unsigned int mulBufferLength; // Printed text is cut to this
};

inline void(__thiscall* FEWideString_Reserve)(FEWideString* WideString, unsigned int Length) = (void(__thiscall*)(FEWideString*, unsigned int))ADDR(0x594DA0); // Reallocates the text buffer when Length is longer than the text, sets the capacity
