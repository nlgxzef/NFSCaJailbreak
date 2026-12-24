#include "stdafx.h"
#include "Timer.h"
#include "PCFNGs.h"
#include "FEBootFlowStateManager.h"
#include "Settings.h"

static void WriteTwoDigits(char* String, int Value, bool Blank)
{
	String[0] = Blank && Value < 10 ? ' ' : (char)('0' + Value / 10 % 10);
	String[1] = (char)('0' + Value % 10);
}

// PC's separators for the current language (PrintToString 0x6A2720)
static void GetSeparators(char& Hour, char& Minute, char& Second)
{
	Hour = ':', Minute = ':', Second = '.';
	switch (GetCurrentLanguage())
	{
	case 2: case 5: case 17: Second = ','; break;
	case 6: case 7: case 18: Hour = '.', Minute = '.', Second = ','; break;
	case 8: Second = ':'; break;
	case 9: Hour = '.', Second = ','; break;
	}
}

// PC's PrintToString (0x6A2720)
static void PrintPCTime(int Ticks, char* String, int Flags)
{
	if (Ticks == TIMER_INVALID) Ticks = 0;
	if (Ticks < 0)
	{
		Ticks = -Ticks;
		Flags |= TIMER_PRINT_NEGATIVE;
	}
	int Hundredths = Ticks % TIMER_TICKS_PER_SECOND / (TIMER_TICKS_PER_SECOND / 100);
	int Seconds = Ticks / TIMER_TICKS_PER_SECOND % 60;
	int Minutes = Ticks / (TIMER_TICKS_PER_SECOND * 60) % 60;
	int Hours = Ticks / (TIMER_TICKS_PER_SECOND * 3600);

	const bool LeadingZeroes = PCHUDTimerFormat == PCHUDTIMER_LEADINGZEROES;
	char HourSeparator, MinuteSeparator, SecondSeparator;
	GetSeparators(HourSeparator, MinuteSeparator, SecondSeparator);

	bool SignNeedsRoom; // No blank in front to put the sign on
	if (Hours)
	{
		WriteTwoDigits(String, Hours, !LeadingZeroes);
		String[2] = HourSeparator;
		WriteTwoDigits(String + 3, Minutes, false);
		String[5] = MinuteSeparator;
		WriteTwoDigits(String + 6, Seconds, false);
		String[8] = 0;
		SignNeedsRoom = Hours > 9;
	}
	else if (Minutes || LeadingZeroes)
	{
		WriteTwoDigits(String, Minutes, !LeadingZeroes);
		String[2] = MinuteSeparator;
		WriteTwoDigits(String + 3, Seconds, false);
		String[5] = SecondSeparator;
		WriteTwoDigits(String + 6, Hundredths, false);
		String[8] = 0;
		SignNeedsRoom = Minutes > 9;
	}
	else if (Seconds)
	{
		WriteTwoDigits(String, Seconds, true);
		String[2] = SecondSeparator;
		WriteTwoDigits(String + 3, Hundredths, false);
		String[5] = 0;
		SignNeedsRoom = Seconds > 9;
	}
	else
	{
		String[0] = '0';
		String[1] = SecondSeparator;
		WriteTwoDigits(String + 2, Hundredths, false);
		String[4] = 0;
		SignNeedsRoom = true;
	}

	const bool Signed = (Flags & (TIMER_PRINT_NEGATIVE | TIMER_PRINT_PLUS)) != 0;
	if (Signed && SignNeedsRoom)
	{
		size_t Length = strlen(String);
		if (!(Flags & TIMER_PRINT_KEEPLAST)) Length--;
		memmove(String + 1, String, Length);
		String[Length + 1] = 0;
	}
	if (!Hours && (Flags & TIMER_PRINT_NOHUNDREDTHS)) String[strlen(String) - 3] = 0;
	if (Signed) String[0] = (Flags & TIMER_PRINT_NEGATIVE) ? '-' : '+';
}

void __fastcall Timer_PrintToString_HUD_Hook(int* Timer, void*, char* String, int Flags)
{
	if (PCHUDTimerFormat != PCHUDTIMER_GVR && !(Flags & TIMER_PRINT_THOUSANDTHS) && PCFNGs_IsPCHUD()) PrintPCTime(*Timer, String, Flags);
	else Timer_PrintToString(Timer, String, Flags);
}
