#pragma once

typedef unsigned char BYTE;
typedef unsigned int Hash;

// Calls a virtual function by its vtable slot
template <typename R = void, typename... A> R VCall(void* This, int Slot, A... Args)
{
	return ((R(__thiscall*)(void*, A...))((*(void***)This)[Slot]))(This, Args...);
}
