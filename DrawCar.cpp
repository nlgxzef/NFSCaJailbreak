#include "stdafx.h"
#include "DrawCar.h"
#include "Settings.h"
#include "GRaceStatus.h"
#include "ArcadeCareer.h"
#include "INIS.h"
#include "IWingman.h"

// [HUD] BossIcon: GVR's BOSS icon over every boss, in Arcade Career races only or in every race, or never.
// GVR gives it to its own bosses only (ISimable slot 10, set by its boss AI). The game's boss is GRaceStatus::GetMainBoss's racer, as the boss NIS and music pick it;
// its forced boss ID fallback (0xA271CC) picks any opponent, so the racer must have a crew member.
static bool IsBossIconShown()
{
	return BossIcon == BOSSICON_ALL || (BossIcon == BOSSICON_ARCADECAREER && ArcadeCareer::IsRaceActive());
}

static bool IsCarbonBoss(DrawCar* Car)
{
	if (!Car->mIOwner) return false;
	GRaceStatus* RaceStatus = GetRaceStatus();
	if (!RaceStatus) return false;
	GRacerInfo* Boss = GRaceStatus_GetMainBoss(RaceStatus);
	return Boss && Boss->mCrewMember && Boss->mhSimable == Car->mIOwner->mHandle;
}

// 0x6B9DF0 (DrawCar::OnService), port of PC
// GVR replaced the wingman and wingman target icons above cars with its own icons (5-10, boss race icons etc.) and never sets the drafting amount (slipstream effect).
// Put PC's icons and drafting amount back and remove GVR's icons.
void __fastcall DrawCar_OnService_Hook(DrawCar* Car, void*, Pkt_Car_Service* Packet)
{
	hb_DrawCar_OnService.fun(Car, Packet);
	if (BossIcon != BOSSICON_GVR && !IsBossIconShown())
	{
		if (Packet->mIcon == kCarIcon_GVRBoss)
		{
			Packet->mIcon = kCarIcon_None;
			Packet->mIconStatus = kCarIconStatus_Disabled;
		}
	}
	else if (BossIcon != BOSSICON_GVR && Packet->mIcon != kCarIcon_GVRBoss && IsCarbonBoss(Car))
	{
		// As GVR sets it for its bosses
		Packet->mIcon = kCarIcon_GVRBoss;
		Packet->mIconStatus = kCarIconStatus_Activated;
		Packet->mIconScale = GetGManager()->mCarIconScale;
	}
	if (WingmanIcons == WINGMANICONS_GVR || Packet->mIcon == kCarIcon_GVRBoss) return; // GVR's BOSS icon stays: PC's wingman target icon is GVR's red P1 circle, the boss is often the target
	Packet->mIcon = kCarIcon_None;
	Packet->mIconStatus = kCarIconStatus_Disabled;
	if (*(void**)_INIS_mInstance) return;

	IWingman* Wingman = (IWingman*)Car->mIOwner->Find(IWingman_IHandle);
	eCarIcon Icon = kCarIcon_None;
	if (Wingman)
	{
		eWingmanRole Role = Wingman->GetWingmanRole();
		if (Role == ROLE_SPEEDY)
		{
			IVehicle* Leader = Wingman->GetLeader();
			if (Leader && Wingman->GetIsWingmanActivated()) Packet->mDraftValue = Leader->GetDraftState()->draftValue != 0.0f ? 1.0f : 0.0f;
		}
		Icon = Role == ROLE_BLOCKY ? kCarIcon_Blocker : Role == ROLE_PATHY ? kCarIcon_Pathfinder : Role == ROLE_SPEEDY ? kCarIcon_Drafter : kCarIcon_None;
	}
	else
	{
		// UTL::Collections::Listable<IWingman>
		IWingman** List = *(IWingman***)_IWingman_ListBegin;
		for (int i = 0; i < *(int*)_IWingman_ListCount; i++)
		{
			if (List[i]->GetWingmanTarget() == Car->mVehicle)
			{
				Wingman = List[i];
				Icon = kCarIcon_Target;
				break;
			}
		}
		if (!Wingman) return;
	}

	eCarIconStatus Status = kCarIconStatus_Disabled;
	if (Wingman->GetIsWingmanActivated()) Status = kCarIconStatus_Activated;
	else if (Wingman->GetIsActivationAllowed()) Status = kCarIconStatus_ActivationAllowed;
	if (WingmanIcons == WINGMANICONS_HIDE_AFTER_RACE && GRaceStatus_IsPlayersRaceOver()) return; // PC keeps them until you leave the race
	Packet->mIcon = Icon;
	Packet->mIconStatus = Status;
	Packet->mIconScale = GetGManager()->mCarIconScale;
}
