#include "stdafx.h"
#include "PCMemcardManager.h"
#include "MemcardManager.h"
#include "ArcadeCareer.h"
#include "PCControllerSettings.h"
#include "DebugLog.h"
#include "FEObject.h"
#include "FEBootFlowStateManager.h"
#include "ArcadePresets.h"
#include "CustomStrings.h"
#include "UserProfile.h"
#include "Settings.h"
#include "GameDevice.h"
#include "HookReferences.h"
#include "ResourceFiles.h"
#include "Languages.h"
#include "PresetCar.h"
#include "GlobalVariables.h"
#include "InGameFunctions.h"

// 0x6D01D6 (PCMemcardManager::OnBootupCheckDone, GetLocalizedString(0xFAB1E830) = "NFS Carbon")
// Saves go to Documents\<this>. Arcade save formats (FECustomizationRecord etc.) differ from PC, so keep them apart.
const char* GetSaveFolderName_Hook(Hash)
{
	return SaveFolderName;
}

// 0x6C9FA0 (PCMemcardManager vtable + 0x18, from RealmcIface::MemcardInterfaceImpl::_ProcessLoad): loads profiles edited by other tools.
// The game rejects them normally
// Only the checksums are skipped here: a profile of another build (its build tag) is still rejected. Saving writes both checksums as before.
int __fastcall PCMemcardManager_CheckLoadedData_Hook(void* Manager, void*, BYTE* Data)
{
	int Result = PCMemcardManager_CheckLoadedData(Manager, Data);
	if (!Result) return 0;

	if (*(int*)((BYTE*)Manager + MEMCARDMANAGER_SAVETYPE) == 0)
	{
		char Tag[SAVEDATA_VERSIONTAG_SIZE + 1] = {};
		memcpy(Tag, Data + SAVEDATA_VERSIONTAG, SAVEDATA_VERSIONTAG_SIZE);
		if (_stricmp(Tag, (const char*)_gSaveVersionTag) != 0)
		{
			DebugLog("MemcardManager: profile of another build (%s), not loaded", Tag);
			return Result;
		}
	}

	DebugLog("MemcardManager: loaded data checksum doesn't match (edited?), loading anyway");
	return 0;
}
