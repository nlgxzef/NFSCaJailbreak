#include "stdafx.h"
#include "DALIDs.h"
#include "DebugLog.h"
#include "Settings.h"
#include "Interfaces.h"
#include "GRaceStatus.h"
#include "FEngHud.h"
#include "ScreenPrintf.h"
#include "INIS.h"
#include "DALManager.h"
#include "EAXSound.h"
#include <set>
#include <string>
#include <mutex>
#include <unordered_map>
#include <map>
#include <vector>
#include <algorithm>

// TEMPORARY: debug log (drift style, HUD conditions, race start positions)
void DebugLog(const char* Format, ...)
{
	if (!DebugLogEnabled) return;
	static FILE* Log = []
	{
		// The last session's log is kept as NFSCaJailbreak_debug_prev.log, a quick relaunch doesn't lose it
		std::filesystem::path Path = CurrentWorkingDirectory / "NFSCaJailbreak_debug.log";
		std::error_code Error;
		std::filesystem::rename(Path, CurrentWorkingDirectory / "NFSCaJailbreak_debug_prev.log", Error);
		return fopen(Path.string().c_str(), "w");
	}();
	if (!Log) return;
	fprintf(Log, "%8u ", GetTickCount());
	va_list Args;
	va_start(Args, Format);
	vfprintf(Log, Format, Args);
	va_end(Args);
	fprintf(Log, "\n");
	fflush(Log);
}

float* DebugLog_GetPlayerPosition()
{
	if (!GetNumPlayers() || !GetPlayer(0)) return nullptr;
	return GetPlayer(0)->GetPosition();
}

DWORD DebugLog_RaceStartTime = 0;

// TEMPORARY: track streamer loading state (loading count, loaded, needed)
void DebugLog_TrackStreamer(const char* When)
{
	DWORD* TrackStreamer = (DWORD*)ADDR(0xB38B90);
	DebugLog("TrackStreamer %s: loading=%d loaded=%d needed=%d", When, TrackStreamer[88], TrackStreamer[9] + TrackStreamer[10], TrackStreamer[167]);
}

// TEMPORARY ([Debug] AudioTrace): audio files the game opens (first time each) and files it can't open, deduplicated. Streaming threads open files too.
static std::mutex AudioTraceMutex;
static std::set<std::string> AudioTraceSeen;
static FILE*(__cdecl* AudioTrace_fopen)(const char*, const char*) = nullptr;

static bool AudioTrace_IsAudioFile(const char* Path)
{
	std::string Upper(Path);
	for (char& c : Upper) c = (char)toupper((unsigned char)c);
	for (const char* Part : { "SOUND", "AUDIO", "SPEECH", "MUSIC", "\\SFX", ".ABK", ".ASF", ".MUS", ".MPF", ".CSI", ".SPF", ".GIN", ".EXA", ".BNK", ".SNR", ".SNS", ".MAP" })
		if (Upper.find(Part) != std::string::npos) return true;
	return false;
}

static void AudioTrace_Log(const char* Path, bool Opened, DWORD Error)
{
	if (!Path || !*Path) return;
	bool Audio = AudioTrace_IsAudioFile(Path);
	if (Opened && !Audio) return; // Only missing files outside audio
	std::string Key = std::string(Opened ? "+" : "-") + Path;
	{
		std::lock_guard<std::mutex> Lock(AudioTraceMutex);
		if (!AudioTraceSeen.insert(Key).second) return;
	}
	if (Opened) DebugLog("AudioTrace: opened %s", Path);
	else DebugLog("AudioTrace: %s %s (error %u)", Audio ? "missing audio file" : "missing file", Path, Error);
}

static HANDLE WINAPI AudioTrace_CreateFileA(LPCSTR FileName, DWORD Access, DWORD Share, LPSECURITY_ATTRIBUTES Security, DWORD Creation, DWORD Flags, HANDLE Template)
{
	HANDLE File = CreateFileA(FileName, Access, Share, Security, Creation, Flags, Template);
	DWORD Error = GetLastError();
	// Audio files with any disposition (the audio file opener 0x7EDD50 passes its own); missing files only for OPEN_EXISTING (saves and logs create theirs)
	if (Creation == OPEN_EXISTING || (File != INVALID_HANDLE_VALUE && FileName && AudioTrace_IsAudioFile(FileName))) AudioTrace_Log(FileName, File != INVALID_HANDLE_VALUE, Error);
	SetLastError(Error);
	return File;
}

static int(__cdecl* AudioTrace__open)(const char*, int, ...) = nullptr;
static int __cdecl AudioTrace_Open(const char* FileName, int Flags, int Mode)
{
	int File = AudioTrace__open(FileName, Flags, Mode);
	AudioTrace_Log(FileName, File != -1, File == -1 ? (DWORD)errno : 0);
	return File;
}

static FILE* __cdecl AudioTrace_FOpen(const char* FileName, const char* Mode)
{
	FILE* File = AudioTrace_fopen(FileName, Mode);
	DWORD Error = GetLastError();
	if (Mode && Mode[0] == 'r') AudioTrace_Log(FileName, File != nullptr, File ? 0 : (DWORD)errno);
	SetLastError(Error);
	return File;
}

// TEMPORARY: live named audio allocations
struct AudioAllocation
{
	std::string Name;
	int Size;
};
static std::mutex AudioAllocMutex;
static std::unordered_map<void*, AudioAllocation> AudioAllocs;
static std::map<std::string, std::pair<int, long long>> AudioAllocLastTotals; // Name: count, bytes at the last report
static void*(__stdcall* AudioMalloc_Original)(int, const char*, int) = nullptr;
static void(__cdecl* bFree_Original)(void*) = nullptr;

// AEMS banks and CSIS interfaces are logged one by one
static bool IsSoundBankName(const std::string& Name)
{
	if (Name.size() < 4) return false;
	const char* Extension = Name.c_str() + Name.size() - 4;
	return !_stricmp(Extension, ".csi") || !_stricmp(Extension, ".abk");
}

static void* __stdcall AudioMalloc_Track(int Size, const char* Name, int Flag)
{
	void* Pointer = AudioMalloc_Original(Size, Name, Flag);
	if (Pointer)
	{
		std::string NameCopy = Name ? std::string(Name, strnlen(Name, 64)) : "?";
		if (IsSoundBankName(NameCopy)) DebugLog("AudioTrace: %s allocated, %d bytes at %p, from %08X", NameCopy.c_str(), Size, Pointer, (DWORD)_ReturnAddress());
		std::lock_guard<std::mutex> Lock(AudioAllocMutex);
		AudioAllocs[Pointer] = { std::move(NameCopy), Size };
	}
	return Pointer;
}

static void __cdecl bFree_Track(void* Pointer)
{
	if (Pointer)
	{
		std::string Freed;
		{
			std::lock_guard<std::mutex> Lock(AudioAllocMutex);
			auto Allocation = AudioAllocs.find(Pointer);
			if (Allocation != AudioAllocs.end())
			{
				if (IsSoundBankName(Allocation->second.Name)) Freed = std::move(Allocation->second.Name);
				AudioAllocs.erase(Allocation);
			}
		}
		if (!Freed.empty()) DebugLog("AudioTrace: %s freed (%p), from %08X", Freed.c_str(), Pointer, (DWORD)_ReturnAddress());
	}
	bFree_Original(Pointer);
}

// Jumps from Address to Hook; returns a trampoline that runs the Stolen bytes (whole, position independent instructions) and goes on after them
static void* MakeDetour(DWORD Address, size_t Stolen, void* Hook)
{
	BYTE* Trampoline = (BYTE*)VirtualAlloc(nullptr, 32, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
	if (!Trampoline) return nullptr;
	memcpy(Trampoline, (void*)Address, Stolen);
	Trampoline[Stolen] = 0xE9;
	*(DWORD*)(Trampoline + Stolen + 1) = (Address + Stolen) - (DWORD)(Trampoline + Stolen + 5);
	injector::MakeJMP(Address, Hook, true);
	if (Stolen > 5) injector::MakeNOP(Address + 5, Stolen - 5, true);
	return Trampoline;
}

static void DebugLog_AudioAllocations(const char* When)
{
	if (!AudioMalloc_Original) return;
	std::map<std::string, std::pair<int, long long>> Totals;
	{
		std::lock_guard<std::mutex> Lock(AudioAllocMutex);
		for (auto& Allocation : AudioAllocs)
		{
			auto& Total = Totals[Allocation.second.Name];
			Total.first++;
			Total.second += Allocation.second.Size;
		}
	}
	long long Bytes = 0;
	int Count = 0;
	for (auto& Total : Totals) { Count += Total.second.first; Bytes += Total.second.second; }
	DebugLog("Audio allocations %s: %d live, %lld KB, %u names", When, Count, Bytes / 1024, (unsigned)Totals.size());

	std::vector<std::pair<std::string, std::pair<int, long long>>> Sorted(Totals.begin(), Totals.end());
	std::sort(Sorted.begin(), Sorted.end(), [](auto& A, auto& B) { return A.second.second > B.second.second; });
	for (size_t i = 0; i < Sorted.size() && i < 25; i++)
		DebugLog("  %8lld KB %5d x %s", Sorted[i].second.second / 1024, Sorted[i].second.first, Sorted[i].first.c_str());

	// What changed since the last report: growing names from race to race are the leak
	if (!AudioAllocLastTotals.empty())
	{
		std::vector<std::pair<long long, std::string>> Changes;
		for (auto& Total : Totals)
		{
			auto Last = AudioAllocLastTotals.find(Total.first);
			long long Delta = Total.second.second - (Last != AudioAllocLastTotals.end() ? Last->second.second : 0);
			int CountDelta = Total.second.first - (Last != AudioAllocLastTotals.end() ? Last->second.first : 0);
			if (Delta || CountDelta) Changes.push_back({ Delta, Total.first + " (" + std::to_string(CountDelta) + " allocations)" });
		}
		for (auto& Last : AudioAllocLastTotals)
			if (!Totals.count(Last.first)) Changes.push_back({ -Last.second.second, Last.first + " (gone)" });
		std::sort(Changes.begin(), Changes.end(), [](auto& A, auto& B) { return llabs(A.first) > llabs(B.first); });
		for (size_t i = 0; i < Changes.size() && i < 25; i++)
			DebugLog("  change %+8lld KB %s", Changes[i].first / 1024, Changes[i].second.c_str());
	}
	AudioAllocLastTotals = std::move(Totals);
}

// TEMPORARY: sounds whose class isn't in any registered interface, once each between two audio reports
static std::mutex CsisMissingMutex;
static std::set<std::string> CsisMissing;
static int(__cdecl* Csis_FindHandle_Original)(void*, const char**, int, int, int) = nullptr;

static int __cdecl Csis_FindHandle_Trace(void* Handle, const char** Id, int Arg3, int ListOffset, int CountOffset)
{
	int Result = Csis_FindHandle_Original(Handle, Id, Arg3, ListOffset, CountOffset);
	if (Result < 0 && Id && Id[0])
	{
		std::lock_guard<std::mutex> Lock(CsisMissingMutex);
		if (CsisMissing.insert(Id[0]).second) DebugLog("AudioTrace: CSIS class %s not found (%d), its sounds can't play, from %08X", Id[0], Result, (DWORD)_ReturnAddress());
	}
	return Result;
}

// TEMPORARY: the sound system's state, to compare one race with the next
void DebugLog_AudioState(const char* When)
{
	if (!AudioMalloc_Original) return;
	{
		std::lock_guard<std::mutex> Lock(CsisMissingMutex);
		CsisMissing.clear();
	}

	BYTE* Sound = *(BYTE**)_EAXSound_mInstance;
	std::string StateMgrs;
	for (int i = 0; i < 13; i++) StateMgrs += ((void**)_EAXSound_StateMgrs)[i] ? '1' : '0';
	DebugLog("Audio state %s: sound flags %X, EAXSound %p, sound mode %d (last %d), state managers %s, mix map %p, mix master %p", When, *(int*)_SoundFlags, Sound,
		Sound ? *(int*)(Sound + 104) : -1, Sound ? *(int*)(Sound + 108) : -1, StateMgrs.c_str(), *(void**)ADDR(0x9FF3A4), *(void**)ADDR(0xA01BB0));

	int NumInterfaces = 0;
	for (BYTE* Node = *(BYTE**)_CsisInterfaces; Node && NumInterfaces < 32; Node = *(BYTE**)Node, NumInterfaces++)
	{
		BYTE* File = Node - 32;
		std::string Name = "?";
		{
			std::lock_guard<std::mutex> Lock(AudioAllocMutex);
			auto Allocation = AudioAllocs.find(File);
			if (Allocation != AudioAllocs.end()) Name = Allocation->second.Name;
		}
		DebugLog("  CSIS interface %s (%p): %d functions, %d classes, %d globals", Name.c_str(), File, *(WORD*)(File + 10), *(WORD*)(File + 12), *(WORD*)(File + 14));
	}
	if (!NumInterfaces) DebugLog("  NO CSIS interfaces registered, no AEMS sound can play");

	AemsBank* Banks = (AemsBank*)_EAXAemsManager_Banks;
	int NumBanks = *(int*)_EAXAemsManager_NumBanks;
	for (int i = 0; i < NumBanks && i < 76; i++)
		DebugLog("  AEMS bank %d %s: type %d, %d bytes at %p, slot %p, module %d%s", i, Banks[i].FileName ? Banks[i].FileName : "?", Banks[i].Type, Banks[i].Size, Banks[i].Memory, Banks[i].Slot, Banks[i].Module,
			Banks[i].Loaded ? "" : ", NOT LOADED");
}

static injector::hook_back<int(__cdecl*)(void*, int, int, void*)> hb_SNDAEMS_addmodulebank;

static int __cdecl SNDAEMS_addmodulebank_Trace(void* Bank, int Arg2, int Arg3, void* Callback)
{
	int Module = hb_SNDAEMS_addmodulebank.fun(Bank, Arg2, Arg3, Callback);
	if (Module < 0) DebugLog("AudioTrace: SNDAEMS_addmodulebank FAILED (%d) for the bank at %p", Module, Bank);
	return Module;
}

// TEMPORARY: the audio pool ran out (free 252 bytes) in free roam after an Arcade Career race; overflow goes to the main heap. Shrinking from race to race = audio memory not freed.
void DebugLog_AudioPool(const char* When)
{
	int Pool = *(int*)_AudioMemoryPool;
	DebugLog("Audio pool %s: free %d KB, largest %d KB", When, bCountFreeMemory(Pool) / 1024, bLargestMalloc(Pool) / 1024);
	DebugLog_AudioAllocations(When);
	DebugLog_AudioState(When);
}

// TEMPORARY: every car alive (each has its engine sound in the audio pool). Cars left from the last race show up here again.
void DebugLog_Vehicles(const char* When)
{
	static const char* const ClassNames[] = { "human", "traffic", "cop", "racer", "none", "nis", "remote", "remote racer", "ghost" };
	IVehicle** List = GetVehicleList(VEHICLE_ALL).Vehicles;
	unsigned int Count = GetVehicleList(VEHICLE_ALL).Count;
	DebugLog("Vehicles %s: %u", When, Count);
	for (unsigned int i = 0; i < Count; i++)
	{
		IVehicle* Vehicle = List[i];
		if (!Vehicle) continue;
		DriverClass Class = Vehicle->GetDriverClass();
		const char* Name = Vehicle->GetVehicleName();
		DebugLog("  Vehicle %u %p: %s, %s", i, Vehicle, Name ? Name : "?", (unsigned)Class < 9 ? ClassNames[Class] : "?");
	}
}

void AudioTrace_Install()
{
	injector::WriteMemory<void*>(IAT_CREATEFILEA, AudioTrace_CreateFileA, true);
	AudioTrace_fopen = injector::ReadMemory<decltype(AudioTrace_fopen)>(IAT_FOPEN, true);
	injector::WriteMemory<void*>(IAT_FOPEN, AudioTrace_FOpen, true);
	AudioTrace__open = injector::ReadMemory<decltype(AudioTrace__open)>(IAT__OPEN, true);
	injector::WriteMemory<void*>(IAT__OPEN, AudioTrace_Open, true);
	AudioMalloc_Original = (decltype(AudioMalloc_Original))MakeDetour(AUDIOMALLOC, 5, AudioMalloc_Track); // mov eax, [AudioMemoryPool]
	bFree_Original = (decltype(bFree_Original))MakeDetour(BFREE, 7, bFree_Track); // mov eax, [esp+4]; sub esp, 20h
	Csis_FindHandle_Original = (decltype(Csis_FindHandle_Original))MakeDetour(CSIS_FINDHANDLE, 6, Csis_FindHandle_Trace); // push ebp; mov ebp, esp; sub esp, 0Ch
	EAXSound_StartNewGamePlay_Original = (decltype(EAXSound_StartNewGamePlay_Original))MakeDetour(EAXSOUND_STARTNEWGAMEPLAY, 9, EAXSound_StartNewGamePlay_Trace); // push ebp; xor ebp, ebp; cmp [SoundFlags], ebp
	EAXSound_InitInGame_Original = (decltype(EAXSound_InitInGame_Original))MakeDetour(EAXSOUND_INITINGAME, 7, EAXSound_InitInGame_Trace); // push -1; push SEH handler
	EAXSound_InitFrontend_Original = (decltype(EAXSound_InitFrontend_Original))MakeDetour(EAXSOUND_INITFRONTEND, 7, EAXSound_InitFrontend_Trace); // The same
	EAXSound_UnloadInGame_Original = (decltype(EAXSound_UnloadInGame_Original))MakeDetour(EAXSOUND_UNLOADINGAME, 8, EAXSound_UnloadInGame_Trace); // push esi; mov byte [0x9FF45C], 0
	EAXSound_UnloadInGameSoundBanks_Original = (decltype(EAXSound_UnloadInGameSoundBanks_Original))MakeDetour(EAXSOUND_UNLOADINGAMESOUNDBANKS, 9, EAXSound_UnloadInGameSoundBanks_Trace); // push ebx; xor ebx, ebx; cmp [SoundFlags], ebx
	EAXSound_UnloadFrontEndSoundBanks_Original = (decltype(EAXSound_UnloadFrontEndSoundBanks_Original))MakeDetour(EAXSOUND_UNLOADFRONTENDSOUNDBANKS, 5, EAXSound_UnloadFrontEndSoundBanks_Trace); // mov eax, [SoundFlags]
	hb_SNDAEMS_addmodulebank.fun = injector::MakeCALL(SNDAEMS_ADDMODULEBANK_CALL, SNDAEMS_addmodulebank_Trace, true).get();
	injector::WriteMemory<int>(_AemsDebugPrints, 1, true);
	DebugLog("AudioTrace: installed (audio file opens once each, files that fail to open)");
}

// TEMPORARY: 0x459B60 and 0x7954E0, the game's debug printf
void __cdecl GamePrintf_Log(const char* Format, ...)
{
	char Text[1024];
	va_list Args;
	va_start(Args, Format);
	vsnprintf(Text, sizeof(Text), Format, Args);
	va_end(Args);
	size_t Length = strlen(Text);
	while (Length && (Text[Length - 1] == '\n' || Text[Length - 1] == '\r')) Text[--Length] = 0;
	if (!strncmp(Text, "eGamma::SetBrightness", 21)) // Every frame while a screen fades
	{
		static char LastBrightness[64];
		if (!strncmp(Text, LastBrightness, sizeof(LastBrightness) - 1)) return;
		strncpy_s(LastBrightness, Text, _TRUNCATE);
	}
	DebugLog("printf: %s", Text);
}

// TEMPORARY: race start positions
void DebugLog_RaceStart()
{
	GRaceStatus* RaceStatus = GetRaceStatus();
	if (!RaceStatus) return;
	for (int i = 0; i < RaceStatus->mRacerCount; i++)
	{
		float* Saved = RaceStatus->mRacerInfo[i].mSavedPosition;
		DebugLog("Racer %d saved start %.2f %.2f %.2f", i, Saved[0], Saved[1], Saved[2]);
	}
	float* Position = DebugLog_GetPlayerPosition();
	if (Position) DebugLog("Player at SetRacing %.2f %.2f %.2f", Position[0], Position[1], Position[2]);
	DebugLog_TrackStreamer("at SetRacing");
	DebugLog_AudioPool("at SetRacing");
	DebugLog_Vehicles("at SetRacing");
	DebugLog_RaceStartTime = GetTickCount();
}

// TEMPORARY: pushed FE packages and their fields, logged when they change (at most every 2 seconds)
void DebugLog_Packages()
{
	static std::string Last;
	static DWORD LastTime = 0;
	if (GetTickCount() - LastTime < 2000) return;
	BYTE* FEng = *(BYTE**)ADDR(0xA0B218);
	if (!FEng || !*(BYTE**)FEng) return;
	FEPackage* Package = *(FEPackage**)(*(BYTE**)FEng + 216 + 8);
	std::string Text;
	char Buffer[64];
	for (int n = 0; Package && n < 40; n++, Package = (FEPackage*)Package->next)
	{
		const char* Name = Package->name;
		Text += " | ";
		Text += Name ? Name : "?";
		for (int i = 5; i < 24; i++)
		{
			if (i == 12 || i == 13) continue;
			sprintf_s(Buffer, " %X", ((DWORD*)Package)[i]);
			Text += Buffer;
		}
	}
	if (Text != Last)
	{
		DebugLog("Packages:%s", Text.c_str());
		Last = Text;
		LastTime = GetTickCount();
	}
}

// TEMPORARY: package messages, repeats within a second skipped
void __cdecl DebugLog_PackageMessage(Hash Message, FEPackage* Package, void* Caller)
{
	static std::map<unsigned long long, DWORD> LastTimes;
	const char* Name = Package ? Package->name : NULL;
	unsigned long long Key = ((unsigned long long)Message << 32) | (DWORD)(size_t)Package;
	DWORD Now = GetTickCount();
	auto Last = LastTimes.find(Key);
	if (Last != LastTimes.end() && Now - Last->second < 1000) { Last->second = Now; return; }
	LastTimes[Key] = Now;
	DebugLog("Message %08X to %s from %08X", Message, Name ? Name : "(all)", (DWORD)(size_t)Caller);
}

// TEMPORARY: HUD conditions, logged when they change, and the player's position for 5 seconds after the race starts
void DebugLog_Hud(FEngHud* Hud, unsigned int Features)
{
	static int Last[7] = { -2, -2, -2, -2, -2, -2, -2 };
	int Dal5054 = -1;
	DALManager_GetInt((void*)_gTheDALManager, DAL_OPTIONS_WIDESCREEN, &Dal5054, -1, -1, -1);
	int Now[7] = { *(int*)ADDR(0x9D31C0), *(int*)ADDR(0x9D31CC), Hud->mPlayerHudType, Dal5054, Hud->mCurrentWidescreenSetting, *(int*)_INIS_mInstance != 0, (int)Features };
	if (memcmp(Now, Last, sizeof(Now)))
	{
		DebugLog("HUD flow=%d view=%d hudview=%d dal5054=%d hudflag=%d nis=%d features=%08X", Now[0], Now[1], Now[2], Now[3], Now[4], Now[5], Now[6]);
		memcpy(Last, Now, sizeof(Now));
	}

	DebugLog_Packages();

	static DWORD LastPositionLog = 0;
	if (DebugLog_RaceStartTime && GetTickCount() - DebugLog_RaceStartTime < 5000 && GetTickCount() - LastPositionLog >= 500)
	{
		float* Position = DebugLog_GetPlayerPosition();
		if (Position) DebugLog("Player %.2f %.2f %.2f", Position[0], Position[1], Position[2]);
		DebugLog_TrackStreamer("");
		LastPositionLog = GetTickCount();
	}
}
