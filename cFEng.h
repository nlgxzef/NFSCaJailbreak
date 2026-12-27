#pragma once

#include "Defines.h"
#include "FEPackage.h"

void __fastcall cFEng_QueuePackageMessage_LogHook(void* cFEng, void*, Hash Message, void* Object, struct FEPackage* Package, int Arg4, int Arg5);

inline bool(__thiscall* cFEng_IsPackagePushed)(void* cFEng, const char* Package) = (bool(__thiscall*)(void*, const char*))ADDR(0x541BD0);
inline void(__thiscall* cFEng_QueuePackagePush)(void* cFEng, const char* Package, int Arg) = (void(__thiscall*)(void*, const char*, int))ADDR(0x53AF20);

// 0x5938E0 (66 references)
inline const GameAddress cFEng_QueuePackageMessage_Calls[] =
{
	0x541C49, 0x541C79, 0x541CFF, 0x543855, 0x546AA3, 0x548FB3, 0x548FDA, 0x5493B2, 0x549432, 0x552DB2, 0x552DEE, 0x552E2E,
	0x552E61, 0x5542E1, 0x556EF4, 0x55E4FE, 0x55E54A, 0x55F84C, 0x561515, 0x569928, 0x5718E6, 0x5731FA, 0x594726, 0x59473F,
	0x594762, 0x594775, 0x59478A, 0x59479D, 0x59643F, 0x596488, 0x5964D7, 0x5964F7, 0x59651A, 0x5968C3, 0x596918, 0x59697B,
	0x59732C, 0x597345, 0x59735C, 0x59736F, 0x5973E4, 0x59BAC2, 0x59BAFA, 0x59BB81, 0x59BBAC, 0x59BBC5, 0x59BC41, 0x59BC6C,
	0x59BC85, 0x59BCED, 0x59BD01, 0x59BD32, 0x59BD40, 0x59C08D, 0x59C0A2, 0x59C134, 0x59C1B1, 0x59C1C7, 0x59C1F0, 0x59C209,
	0x59C220, 0x59C233, 0x59C289, 0x59C297, 0x59E3E6, 0x59E432,
};

inline void(__thiscall* cFEng_QueuePackageMessage)(void* cFEng, Hash Message, void* Object, void* Package, int Arg4, int Arg5) = (void(__thiscall*)(void*, Hash, void*, void*, int, int))ADDR(0x5938E0);
inline injector::hook_back<decltype(cFEng_QueuePackageMessage)> hb_cFEng_QueuePackageMessage;

// Game functions (arcade, PC in parentheses)
inline void(__thiscall* cFEng_PushNoControlPackage)(void* cFEng, const char* PackageName, int Priority) = (void(__thiscall*)(void*, const char*, int))ADDR(0x521A00); // (0x572260)

inline void*(__thiscall* cFEng_FindPackageWithControl)(void* cFEng) = (void*(__thiscall*)(void*))ADDR(0x521AA0); // FEPackage* (0x5722F0)
