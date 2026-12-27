#pragma once

#include "InGameFunctions.h"
#include "FEManager.h"
#include "Defines.h"
#include "Languages.h"

enum AutosaveIconState
{
	AUTOSAVEICON_NONE, // The game hides it
	AUTOSAVEICON_WAITING, // The save is done, the icon stays until its minimum time is over
	AUTOSAVEICON_LEAVING, // Fading out
};

// PS3 symbols (MemcardManager::RequestAutosave, arcade 0x52C7E0: if (mAutosaveOn) mAutosaveRequested = true)
struct MemcardManager
{
	BYTE Unknown0[9];
	bool mAutosaveRequested; // Handled by MemcardManager::Update (0x537B70), which calls FEStateManager::OnAutosave
	BYTE UnknownA[11];
	bool mAutosaveOn;
};

static_assert(offsetof(MemcardManager, mAutosaveRequested) == 9);
static_assert(offsetof(MemcardManager, mAutosaveOn) == 21);

#define _MemcardManager_spInstance ADDR(0xA0B414) // MemcardManager*
#define MEMCARDMANAGER_ENTRYNAME 0x88 // char*: <game title><save type prefix><name> of the entry to load/save/delete, the profile's folder name (sub_52C470)

// --- Profiles ([Profile] ProfileFixes) ---
#define _gEnableAliasDelete ADDR(0xA0B418) // bool: FEMemcardStateManager::HandlePadButton5 (0x52CDF0) deletes the highlighted profile of the list (state 41)
#define MEMCARD_LOAD_TOO_MANY_CHECK ADDR(0x5540BB) // FEMemcardStateManager::OnSetMonitorDone: jbe, more than 10 entries -> the "too many saves" dialog instead of the list (PC 0x5AC479)
#define MEMCARD_CREATE_TOO_MANY_CHECK ADDR(0x55ECBA) // FEMemcardStateManager (vtable slot 77): jnb, 10 entries or more -> state 21 instead of creating a profile (PC 0x5B729E)
#define _MemcardManager_Delete_VTableSlots { ADDR(0x8C0078), ADDR(0x8E82C0) } // MemcardManager::Delete (0x52BD20) in the MemcardManager and PCMemcardManager vtables
inline void(__thiscall* MemcardManager_Delete)(void* Manager) = (void(__thiscall*)(void*))ADDR(0x52BD20);
void __fastcall MemcardManager_Delete_Hook(void* Manager);

std::filesystem::path GetSaveFolder(); // Documents\<SaveFolderName>, empty if there's no Documents folder
std::filesystem::path GetProfileFolder(); // Of the profile being loaded or saved (or the last one), empty if there's none

#define MEMCARDMANAGER_SAVETYPE 0x18 // eSaveType: 0 profile
#define MEMCARD_LOAD_DATA_SIGNATURE_CHECK ADDR(0x7ADC7F) // RealmcIface::MemcardInterfaceImpl::_ProcessLoad: jnz, the data's Realmc signature (CalcSignature) doesn't match -> error 8 before the game's check (PC 0x895861)
#define _gSaveVersionTag ADDR(0xAE7AAC) // char[]: build tag written into profiles (MemcardManager::CreateSaveData), profiles of another build don't load
#define SAVEDATA_VERSIONTAG 16 // Offset of the build tag in profile data (after the 16 byte MD5)
#define SAVEDATA_VERSIONTAG_SIZE 20

inline void(*MemcardManager_AddBinarySavable)(DWORD* BinarySavable) = (void(*)(DWORD*))ADDR(0x5383E0);

inline injector::hook_back<decltype(MemcardManager_AddBinarySavable)> hb_MemcardManager_AddBinarySavable;
void MemcardManager_AddBinarySavable_Hook(DWORD* BinarySavable);

// --- Save icon ([HUD] AutosaveIconDuration) ---
// Autosave_Overlay.fng: APPEAR keeps the icon invisible for 600 ms and fades it in until 1000 ms. Saves finish sooner, and the game unloads the package with them.
#define AUTOSAVE_OVERLAY_PACKAGE "Autosave_Overlay.fng"
#define AUTOSAVE_OVERLAY_LEAVE 0x40E73793 // The package's message for its LEAVE script
#define AUTOSAVE_OVERLAY_LEAVE_TIME 300 // ms

#define _FEMemcard_ShowAutosaveIcon_Calls { ADDR(0x57267F), ADDR(0x575905) } // FEMemcardStateManager::HandleStateChange, state 3 (saving), and HandleShowDialog
#define FEMEMCARD_ONSAVEDONE_HIDEICON_CALL ADDR(0x553FD9) // FEMemcardStateManager::OnSaveDone. The other callers (errors, dialogs, pause) still hide it right away
#define _MemcardManager_Update_VTableSlots { ADDR(0x8C0064), ADDR(0x8E82AC) } // MemcardManager::Update (0x537B70) in the MemcardManager and PCMemcardManager vtables
inline void(__thiscall* MemcardManager_Update)(MemcardManager* Manager, int Arg) = (void(__thiscall*)(MemcardManager*, int))ADDR(0x537B70);

void __fastcall MemcardManager_Update_Hook(MemcardManager* Manager, void*, int Arg);

// Profile save (MemcardManager::InitSaveData; PC: 0x5961D0)
#define _MemcardManager_InitSaveDataSlots { ADDR(0x8C00B4), ADDR(0x8E82FC) }
inline int(__thiscall* MemcardManager_InitSaveData)(void* Manager, int SaveType) = (int(__thiscall*)(void*, int))ADDR(0x53FB80);

int __fastcall MemcardManager_InitSaveData_Hook(void* Manager, void*, int SaveType);

#define _MemcardManager_SaveDone_VTableSlots { ADDR(0x8BFFF8), ADDR(0x8E8240) } // 0x52BFF0 in the MemcardManager and PCMemcardManager vtables
inline int(__thiscall* hb_MemcardManager_SaveDone)(void* Manager, int Result) = nullptr;
int __fastcall MemcardManager_SaveDone_Hook(void* Manager, void*, int Result);

#define MEMCARDMANAGER_LOADLOCALE_GETLANGUAGENAME ADDR(0x537CFD) // MemcardManager's locale loader (0x537C90): GetLanguageName (0x5260C0) for "memcard/LOCALE_%s.loc"
#define MEMCARDMANAGER_LOCALEFILE_FORMAT "memcard/LOCALE_%s.loc"

const char* __cdecl MemcardManager_GetLanguageName_Hook(int Language);

extern bool IconEventsToFix;

extern DWORD IconShownTime;

extern AutosaveIconState IconState;
