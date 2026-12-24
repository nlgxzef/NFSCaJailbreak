#include "stdafx.h"
#include "GCareer.h"
#include "DebugLog.h"
#include "GTrigger.h"
#include "Interfaces.h"
#include "ArcadeCareer.h"
#include "Settings.h"
#include "ScreenPrintf.h"
#include "GRaceStatus.h"

// eastl rbtree, in order: node mpNodeRight, mpNodeLeft, mpNodeParent
static DWORD* EastlMap_Next(DWORD* Node)
{
	if (Node[0])
	{
		Node = (DWORD*)Node[0];
		while (Node[1]) Node = (DWORD*)Node[1];
		return Node;
	}
	DWORD* Parent = (DWORD*)Node[2];
	while (Node == (DWORD*)Parent[0])
	{
		Node = Parent;
		Parent = (DWORD*)Parent[2];
	}
	if ((DWORD*)Node[0] != Parent) Node = Parent;
	return Node;
}

// GCareer::IsPlayerCrewWinner, but the winner's crew is the one their crew member belongs to, whatever crew slot the race gave them:
// the player's crew members can have a rival's slot, and a rival whose crew isn't in the race's list keeps slot 0, which can be the player's
bool __fastcall GCareer_IsPlayerCrewWinner_Hook(GCareer* Career, void*, void** WinningCrew)
{
	bool PlayerCrewWon = GCareer_IsPlayerCrewWinner(Career, WinningCrew);

	GRacerInfo* Winner = GRaceStatus_GetWinningPlayerInfo();
	if (!Winner || GRacerInfo_GetIsHuman(Winner)) return PlayerCrewWon;
	if (!Winner->mCrewMember || !Winner->mCrewMember->mOwner || !Career->mPlayerCrew) return PlayerCrewWon;
	bool OwnerIsPlayer = Winner->mCrewMember->mOwner == Career->mPlayerCrew;
	if (OwnerIsPlayer == PlayerCrewWon) return PlayerCrewWon;

	static GRacerInfo* LoggedWinner = nullptr;
	if (LoggedWinner != Winner)
	{
		LoggedWinner = Winner;
		DebugLog("CrewMemberWinFix: %s won for %s crew (crew slot %d)", Winner->mName, OwnerIsPlayer ? "the player's" : "a rival", Winner->mCrewIndex);
	}
	if (WinningCrew) *WinningCrew = Winner->mCrewMember->mOwner;
	return OwnerIsPlayer;
}

// PC 0x62F840: the car lot or safehouse whose trigger this is
GCareerElement* GCareer_FindPremises(GCareer* Career, Hash TriggerKey)
{
	DWORD* End = (DWORD*)&Career->mPremises.mAnchor;
	for (DWORD* Node = (DWORD*)Career->mPremises.mAnchor[1]; Node && Node != End; Node = EastlMap_Next(Node))
	{
		GCareerElement* Premises = (GCareerElement*)Node[5];
		if (!Premises) continue;
		Hash* Key = (Hash*)Attrib_Instance_GetAttributePointer(&Premises->mGameplay, ATTRIB_PREMISES_TRIGGER, 0);
		if (Key && *Key == TriggerKey) return Premises;
	}
	return nullptr;
}

// 0x5FF330, 0x5FF36D, 0x5FFC8B: career updates (race won, career loaded, crew changed), PC refreshes the triggers after the track availability
void __fastcall GCareer_UpdateTrackAvailability_Hook(GCareer* Career, void*)
{
	GCareer_UpdateTrackAvailability(Career);
	GManager_RefreshTriggerAvailability();
}
