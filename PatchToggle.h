#pragma once

#include "stdafx.h"
#include "Defines.h"

// Patches that can be switched back to the game's own code, e.g. per race. Record() keeps the bytes from before and after the install.
struct PatchToggle
{
	DWORD Address;
	size_t Size;
	BYTE Original[24];
	BYTE Patched[24];
};

class PatchGroup
{
	std::vector<PatchToggle> Patches;
	bool On = true;

public:
	template <typename Install>
	void Record(DWORD Address, size_t Size, Install Patch)
	{
		PatchToggle Toggle = { Address, Size };
		memcpy(Toggle.Original, (void*)Address, Size);
		Patch();
		memcpy(Toggle.Patched, (void*)Address, Size);
		Patches.push_back(Toggle);
	}

	// true: the recorded patches, false: the game's code
	void Set(bool Patched)
	{
		if (Patched == On) return;
		On = Patched;
		for (auto& Toggle : Patches) injector::WriteMemoryRaw(Toggle.Address, Patched ? Toggle.Patched : Toggle.Original, Toggle.Size, true);
	}
};
