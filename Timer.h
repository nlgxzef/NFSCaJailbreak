#pragma once

// Timer: int PackedTime, 4000 ticks a second
#define TIMER_TICKS_PER_SECOND 4000
#define TIMER_INVALID 0x7FFFFFFF

// Timer::PrintToString (PC 0x6A2CA0) flags
#define TIMER_PRINT_NEGATIVE 0x01 // '-' first, set for a negative time
#define TIMER_PRINT_PLUS 0x02 // '+' first
#define TIMER_PRINT_KEEPLAST 0x08 // Keeps the last digit a sign in front pushes out
#define TIMER_PRINT_NOHUNDREDTHS 0x10
#define TIMER_PRINT_THOUSANDTHS 0x20 // GVR only (post race results)

inline void(__thiscall* Timer_PrintToString)(int* Timer, char* String, int Flags) = (void(__thiscall*)(int*, char*, int))ADDR(0x6468B0); // Timer* (0x6A2CA0)

// GVR rewrote the formatter (0x6464E0): always one minute digit, so 5 seconds is 0:05.23 and 12 minutes lose their first digit (2:05.23).
// PC (0x6A2720) leaves the parts in front out and a space for the leading zero: " 5.23", " 1:05.23", "12:05.23".
// [HUD] PCHUDTimerFormat: PC's format for the PC HUD's times.
enum PCHUDTimerFormatMode
{
	PCHUDTIMER_GVR, // GVR's format
	PCHUDTIMER_PC, // PC's
	PCHUDTIMER_LEADINGZEROES // Always minutes and two digits: 00:05.23
};

// HUD calls to Timer::PrintToString (the post race results, records and GVR's own HUD texts aren't here)
#define TIMER_PRINTTOSTRING_HUD_CALLS { \
	ADDR(0x57E0AF), /* RaceOverMessage::Update */ \
	ADDR(0x57F4D4), /* PursuitInformation::Update */ \
	ADDR(0x57FCEE), ADDR(0x580207), ADDR(0x580300), /* LeaderBoard and race timers update */ \
	ADDR(0x58056D), /* TimeExtension::Update */ \
	ADDR(0x581350), /* CanyonMeter::UpdateFlashers */ \
	ADDR(0x588D21), ADDR(0x588D8C), ADDR(0x5893C7), /* RaceInformation::Update */ \
	ADDR(0x589501), ADDR(0x5895F2), /* TimeExtension::RequestTimeExtensionMessage */ \
	ADDR(0x60DC72), /* HUD_ShowLoopingMessage */ \
	ADDR(0x6688E5) /* ActiveGame::UpdateHurryUpInHUD */ }

void __fastcall Timer_PrintToString_HUD_Hook(int* Timer, void*, char* String, int Flags);
inline void Timer_PrintToHUDString(int* Timer, char* String, int Flags) { Timer_PrintToString_HUD_Hook(Timer, nullptr, String, Flags); }
