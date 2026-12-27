#pragma once

#include "ActionQueue.h"
#include "Defines.h"

// Cheat codes: the player types them in the main menu (PCWndProc's WM_CHAR -> 0x499E00)

enum EasterEggsItem // PS3 symbols
{
	EASTER_EGG_AUTOZONE_VINYL,
	EASTER_EGG_CASTROL_VINYL,
	EASTER_EGG_CASTROL_CASH,
	EASTER_EGG_CHROME_CARS,
	EASTER_EGG_COOPER_TIRE_LOGO,
	EASTER_EGG_CORVETTE_INTERCEPTOR,
	EASTER_EGG_CROSS_CORVETTE,
	EASTER_EGG_DUMP_TRUCK,
	EASTER_EGG_FIRE_ENGINE,
	EASTER_EGG_INFINITE_CREW_CHARGE,
	EASTER_EGG_INFINITE_NITROUS,
	EASTER_EGG_INFINITE_SPEEDBREAKER,
	EASTER_EGG_MAZDA_DEALERSHIP,
	EASTER_EGG_NFS_LOGO_VINYLS,
	EASTER_EGG_NFS_SPECIAL_LOGO_VINYLS,
	EASTER_EGG_RHINO,
	EASTER_EGG_PHARRELL_LOGO_VINYLS,
	EASTER_EGG_UNLOCK_ALL_THINGS,
	EASTER_EGG_MAZDA_SPEED3,
	EASTER_EGG_DEMO_TERRITORY,
	EASTER_EGG_DEMO_ASTIN_MARTIN,
	EASTER_EGG_DEMO_DODGE_CHARGER,

	EASTER_EGG_ONLINE_REWARD_CARDS = 100 // Jailbreak's
};

struct EasterEggsData // EasterEggs::EasterEggsData, with PC's typed codes instead of PS3's buttons
{
	char code[36];
	int item; // EasterEggsItem
	int group; // Codes of the same group (not 0) turn each other off
	Hash unlock_message; // Shown in a dialog
	bool unlocked;
	bool persistent;
	bool enabled;
};

static_assert(sizeof(EasterEggsData) == 52);

struct EasterEggs // PS3 symbols, PC and arcade layout
{
	void* vtable;
	ActionQueue* EasterEggActionQ;
	bool ButtonsEnabled;
	bool HaveUnlockMessage;
	Hash UnlockMessage;
	EasterEggsData* EasterEggsTable;
	unsigned int NumberOfEasterEggs;
	char KeyBuffer[32];
	unsigned int NumberOfKeys;
	int Unknown3C;
	bool Activated;
};

static_assert(offsetof(EasterEggs, NumberOfEasterEggs) == 20);
static_assert(offsetof(EasterEggs, NumberOfKeys) == 56);
static_assert(offsetof(EasterEggs, Activated) == 64);

#define _gEasterEggs ADDR(0x9CB420) // EasterEggs
#define EASTEREGG_KEYBUFFER_SIZE 32 // Longest code that can match
