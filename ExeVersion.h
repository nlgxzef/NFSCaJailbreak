#pragma once

// The source has the addresses of the September 2008 CarbonRelease.exe, inside ADDR(...) or in a list of GameAddress.
// The Debug_June and Release_June configurations define CARBONRELEASE_JUNE, which turns them into the June 2008 addresses from JuneAddresses.h
// when compiling. An address that isn't there is a compile error (C7595) on the line that uses it.
// In inline assembly ADDR doesn't work: use an enum constant made with it.

#define CARBONRELEASE_ENTRYPOINT_SEPTEMBER 0x797666 // 15 September 2008, 6.713.344 bytes
#define CARBONRELEASE_ENTRYPOINT_JUNE 0x79570C // 16 June 2008, 6.705.152 bytes
#define CARBONRELEASE_SIZE_SEPTEMBER "6,40 MB (6.713.344 bytes)"
#define CARBONRELEASE_SIZE_JUNE "6,39 MB (6.705.152 bytes)"

#ifdef CARBONRELEASE_JUNE

#include "JuneAddresses.h"

void ThisAddressIsNotInJuneAddresses(); // Not constexpr, so reaching it stops the build

consteval int FindJuneAddress(int September)
{
	int First = 0, Last = (int)_countof(JuneAddresses) - 1;
	while (First <= Last)
	{
		int Middle = (First + Last) / 2;
		if (JuneAddresses[Middle].September == September) return JuneAddresses[Middle].June;
		if (JuneAddresses[Middle].September < September) First = Middle + 1;
		else Last = Middle - 1;
	}
	ThisAddressIsNotInJuneAddresses();
	return 0;
}

consteval bool AreJuneAddressesSorted()
{
	for (int i = 1; i < (int)_countof(JuneAddresses); i++)
		if (JuneAddresses[i - 1].September >= JuneAddresses[i].September) return false;
	return true;
}
static_assert(AreJuneAddressesSorted(), "JuneAddresses.h has to be sorted by the September address");

consteval int GetJuneAddress(int September)
{
	int June = FindJuneAddress(September);
	if (!June) ThisAddressIsNotInJuneAddresses();
	return June;
}

#define ADDR(Address) GetJuneAddress(Address)

// An address in a list, 0 if the June exe doesn't have it
struct GameAddress
{
	DWORD Address;

	consteval GameAddress(int September) : Address(FindJuneAddress(September)) {}
	constexpr operator DWORD() const { return Address; }
};

#define CARBONRELEASE_ENTRYPOINT CARBONRELEASE_ENTRYPOINT_JUNE
#define THIS_BUILD_NAME "June 2008"
#define OTHER_BUILD_NAME "September 2008"
#define OTHER_BUILD_EXE_SIZE CARBONRELEASE_SIZE_SEPTEMBER

#define JUNE_INITIALIZEEVERYTHING_DONGLEERROR_VALUE 0x651CA7 // June address. mov byte_A200E8, 1: the value. The game quits if it stays 1 (it's set to 0 once the dongle is found)
#define JUNE_INITIALIZEEVERYTHING_DONGLECHECK 0x651CA8
#define JUNE_INITIALIZEEVERYTHING_DONGLECHECK_END 0x651D45

#else

#define ADDR(Address) Address
typedef DWORD GameAddress;

#define CARBONRELEASE_ENTRYPOINT CARBONRELEASE_ENTRYPOINT_SEPTEMBER
#define THIS_BUILD_NAME "September 2008"
#define OTHER_BUILD_NAME "June 2008"
#define OTHER_BUILD_EXE_SIZE CARBONRELEASE_SIZE_JUNE

#endif
