#pragma once

// FEAnyMovieScreen (vtable 0x8C124C)
#define FEANYMOVIESCREEN_NOTIFICATIONMESSAGE_SLOT ADDR(0x8C1250) // 0x5582D0

inline int(__thiscall* hb_FEAnyMovieScreen_NotificationMessage)(void* Screen, unsigned int Message, void* Object, unsigned int Param1, unsigned int Param2) = nullptr;
int __fastcall FEAnyMovieScreen_NotificationMessage_Hook(void* Screen, void*, unsigned int Message, void* Object, unsigned int Param1, unsigned int Param2);
