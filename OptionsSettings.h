#pragma once

#include "Defines.h"
#include "IMemcardSavable.h"

struct VideoSettings : IMemcardSavable
{
	float FEScale; // DAL 5001
	float ScreenOffsetX; // DAL 5002
	float ScreenOffsetY; // DAL 5003
	bool WideScreen; // DAL 5054
};

struct PlayerSettings : IMemcardSavable
{
	bool GaugesOn;
	bool PositionOn;
	bool LapInfoOn;
	bool ScoreOn;
	bool Rumble;
	bool LeaderboardOn;
	bool CrewInfoOn;
	bool TransmissionPromptOn;
	bool DriveWithAnalog;
	int SensitivitySetting;
	int Config;
	int CurCam;
	BYTE SplitTimeType;
	BYTE Transmission;
	BYTE Handling;
	BYTE Player;
};

struct OptionsSettings
{
	VideoSettings TheVideoSettings;
	BYTE TheGameplaySettings[0x28]; // GameplaySettings
	BYTE TheAudioSettings[0x48]; // AudioSettings
	PlayerSettings ThePlayerSettings[2];
	// PC and Arcade have more after this (PS3 ends here)
};

inline void(__thiscall* OptionsSettings_Default)(OptionsSettings* Settings) = (void(__thiscall*)(OptionsSettings*))ADDR(0x487880); // Video, gameplay, audio and player settings
static_assert(offsetof(OptionsSettings, ThePlayerSettings) == 0x90);
static_assert(sizeof(PlayerSettings) == 0x2C);
static_assert(sizeof(VideoSettings) == 0x20);
