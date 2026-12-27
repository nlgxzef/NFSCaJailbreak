#include "stdafx.h"
#include "ExeVersion.h"
#include "JailbreakStuff.h"

// There is a build for each supported .exe, with the same file name. The wrong one says which release to get and unloads itself (DllMain returns FALSE).
BOOL APIENTRY DllMain(HMODULE /*hModule*/, DWORD reason, LPVOID /*lpReserved*/)
{
	if (reason == DLL_PROCESS_ATTACH)
	{
		uintptr_t base = (uintptr_t)GetModuleHandleA(NULL);
		IMAGE_DOS_HEADER* dos = (IMAGE_DOS_HEADER*)(base);
		IMAGE_NT_HEADERS* nt = (IMAGE_NT_HEADERS*)(base + dos->e_lfanew);
		uintptr_t EntryPoint = base + nt->OptionalHeader.AddressOfEntryPoint + (0x400000 - base);

		if (EntryPoint == CARBONRELEASE_ENTRYPOINT) // Check if .exe file is compatible - Thanks to thelink2012 and MWisBest
		{
			Init();
		}
		else if (EntryPoint == CARBONRELEASE_ENTRYPOINT_SEPTEMBER || EntryPoint == CARBONRELEASE_ENTRYPOINT_JUNE)
		{
			MessageBoxA(NULL, "This is the " THIS_BUILD_NAME " version of NFSC Arcade Jailbreak, but your CarbonRelease.exe is from " OTHER_BUILD_NAME " (" OTHER_BUILD_EXE_SIZE ").\nPlease download the " OTHER_BUILD_NAME " version.", "NFSC Arcade Jailbreak", MB_ICONERROR);
			return FALSE;
		}
		else
		{
			MessageBoxA(NULL, "This .exe is not supported.\nPlease use GlobalVR Arcade CarbonRelease.exe from June 2008 (" CARBONRELEASE_SIZE_JUNE ") or September 2008 (" CARBONRELEASE_SIZE_SEPTEMBER ").", "NFSC Arcade Jailbreak", MB_ICONERROR);
			return FALSE;
		}
	}
	return TRUE;
}
