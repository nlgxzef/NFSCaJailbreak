#pragma once

inline void*(__thiscall* UTL_COM_Object_IList_Find)(void* List, void* Handle) = (void*(__thiscall*)(void*, void*))ADDR(0x5CDE30);
inline DWORD*(*UTL_Collections_KeyedNode_Search)(void* Begin, void* End, void* Key) = (DWORD*(*)(void*, void*, void*))ADDR(0x5CDE80);
