#pragma once

#include "Defines.h"

// PS3 symbols, same layout on PC and Arcade
struct GIcon
{
	BYTE mType; // GIcon::Type
	BYTE mFlags;
	short mSectionID;
	short mCombSectionID;
	WORD mRotation;
	void* mModel; // WorldModel*
	void* mEmitter; // AcidEffect*
	float mPosition[3];
	unsigned int mRaceHash;
	unsigned int mColour;
	Hash mTexHash;
};

#define GICON_FLAG_ENABLED 0x01
#define GICON_FLAG_SHOWN 0x02 // GManager::GatherVisibleIcons (minimap, world map) wants both

#define GICON_TYPE_RANDOMENCOUNTER 20

#define GICON_FLAG_FLASH 0x80

// --- Pursuit breakers ([HUD] PursuitBreakerIcons) ---
// PC makes a GIcon for each "IconMarker" of the map, hides it when its pursuit breaker is used and shows it again when the props are restored.
// GVR emptied the first two functions. The markers, the texture and the restoring (0x5D94F0) are still there.
#define GICON_TYPE_PURSUITBREAKER 14
static_assert(offsetof(GIcon, mRaceHash) == 0x1C);
static_assert(offsetof(GIcon, mTexHash) == 0x24);
