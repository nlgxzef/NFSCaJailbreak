#pragma once

#include "InGameFunctions.h"
#include "FEObject.h"
#include "FEPackage.h"

// --- Platform objects in FNGs ([Display] UseConsoleFEngObjects) ---
// cFEngGameInterface::PackageWasLoaded runs an FEObjectCallback over every object of a package that just loaded. The platform picks which:
//   PC and the arcade: FEngHideConsoleObjects hides objects flagged FEOBJECT_FLAG_CONSOLE_ONLY
//   PS3: FEngHidePCObjects hides objects flagged FEOBJECT_FLAG_PC_ONLY (FE::Object::SetVisibility(false))
// Both also clear FEOBJECT_FLAG_10000000 and set FEOBJECT_FLAG_DIRTY on the objects they hide (flags in FEObject.h).
#define FENGHIDECONSOLEOBJECTS_CALLBACK_VTABLE ADDR(0x8BAF88) // FEngHideConsoleObjects vtable (0x8BAF84): Callback (0x52EAD0, PC 0x583D70)

bool __fastcall FEngHidePCObjects_Callback(void* Callback, void*, FEObject* Object); // __thiscall bool(FEObject*)

void __fastcall cFEngGameInterface_EndPackageRendering_Hook(void* GameInterface, void*, FEPackage* Package);
