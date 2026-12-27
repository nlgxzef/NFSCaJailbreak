#pragma once

#include "InGameFunctions.h"
#include "Defines.h"

enum GameActionID // PS3 symbols (ActionID), only the used ones
{
	CAMERAACTION_DEBUG = 37,
	DEBUGACTION_MOVE_LEFT = 73,
	DEBUGACTION_MOVE_RIGHT = 74,
};

// PS3 symbols, same layout on PC and Arcade
struct ActionData
{
	int mID; // GameActionID
	int mDevice;
	float mValue;
};

// Attrib::Gen::controller, PC checks the flag in SimSystem::PauseInput
struct ControllerAttributes
{
	struct Layout
	{
		DWORD Unknown0;
		bool Pausable;
	};

	void* mCollection; // Attrib::Instance
	Layout* mLayout;
	DWORD Unknown8[2];
};

struct ActionQueue
{
	int mNumElements; // UCircularQueue<ActionData, 50>
	int mTail;
	int mHead;
	int mSize;
	ActionData mElements[50];
	int mPort;
	int mState;
	void* mMappings; // InputMapping*
	ControllerAttributes mAttributes;
	const char* mQueueName;
	int mUniqueID;
	bool mConnected;
	bool mRequired;
	int mActionTime;
	int mActivationTime;
	bool mDebouncing;
};

static_assert(offsetof(ActionQueue, mPort) == 616);
static_assert(offsetof(ActionQueue, mAttributes) == 628);
static_assert(offsetof(ActionQueue, mConnected) == 652);
static_assert(sizeof(ActionQueue) == 0x29C);

#define ACTIONQUEUE_CONFIG_FRONTEND 0x82D21520 // The controller attributes of the menus' queues (WorldMapMain, FeGarageMain)

inline ActionQueue*(__thiscall* ActionQueue_ActionQueue)(ActionQueue* Queue, int Port, Hash Config, const char* Name, bool Required) = (ActionQueue*(__thiscall*)(ActionQueue*, int, Hash, const char*, bool))ADDR(0x63E9E0);
inline void(__thiscall* ActionQueue_dtActionQueue)(ActionQueue* Queue) = (void(__thiscall*)(ActionQueue*))ADDR(0x63D8B0);
inline bool(__thiscall* ActionQueue_IsEnabled)(ActionQueue* Queue) = (bool(__thiscall*)(ActionQueue*))ADDR(0x62AA50);
inline void(__thiscall* ActionQueue_Enable)(ActionQueue* Queue, bool Enable) = (void(__thiscall*)(ActionQueue*, bool))ADDR(0x63C9C0);
inline ActionData**(__thiscall* ActionQueue_GetAction)(ActionQueue* Queue, ActionData** Action) = (ActionData**(__thiscall*)(ActionQueue*, ActionData**))ADDR(0x631C30); // NULL when empty
inline void(__thiscall* ActionQueue_PopAction)(ActionQueue* Queue) = (void(__thiscall*)(ActionQueue*))ADDR(0x631C00);

#define _ActionQueue_List ADDR(0xA1FEC4)      // ActionQueue**, UTL::Collections::Listable<ActionQueue, 20>
#define _ActionQueue_ListCount ADDR(0xA1FECC) // unsigned int
