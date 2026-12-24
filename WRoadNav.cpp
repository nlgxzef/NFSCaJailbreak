#include "stdafx.h"
#include "GRaceStatus.h"
#include "GlobalVariables.h"
#include "DebugLog.h"
#include "Settings.h"
#include "GRaceParameters.h"
#include "GRacerInfo.h"
#include "Interfaces.h"
#include "ArcadeCareer.h"
#include "WRoadNetwork.h"
#include "WRoadNav.h"

// PC WRoadNetwork 0x7EB6C0: the node's first segment that isn't a junction
static WRoadSegment* GetNonDecisionSegment(WRoadNode* Node)
{
	WRoadSegment* Segments = *(WRoadSegment**)_WRoadNetwork_Segments;
	for (int i = 0; i < Node->fNumSegments && i < _countof(Node->fSegmentIndex); i++)
	{
		WRoadSegment* Segment = &Segments[Node->fSegmentIndex[i]];
		if (!(Segment->fFlags & WROADSEGMENT_FLAG_DECISION)) return Segment;
	}
	return nullptr;
}

// PC 0x7ED2A0 (WRoadNav::GetSideRouteShortcutNumber), not in the arcade build
int WRoadNav_GetSideRouteShortcutNumber(WRoadNav* Nav)
{
	if (!Nav || !Nav->fValid) return -1;
	int Index = Nav->mCurrentCookie.SegmentNumber;
	WRoadSegment* Segments = *(WRoadSegment**)_WRoadNetwork_Segments;
	WRoadNode* Nodes = *(WRoadNode**)_WRoadNetwork_Nodes;
	if (!Segments || !Nodes || Index >= *(int*)_WRoadNetwork_NumSegments) return -1;

	WRoadSegment* Segment = &Segments[Index];
	if (Segment->fFlags & WROADSEGMENT_FLAG_DECISION) // On a junction: the road it leads to, the nav's end first
	{
		WRoadNode* Ends[2] = { &Nodes[Segment->fNodeIndex[0]], &Nodes[Segment->fNodeIndex[1]] };
		int End = Nav->fNodeInd & 1;
		Segment = GetNonDecisionSegment(Ends[End]);
		if (!Segment || !(Segment->fFlags & WROADSEGMENT_FLAG_SHORTCUT)) Segment = GetNonDecisionSegment(Ends[End ^ 1]);
	}
	if (Segment && (Segment->fFlags & WROADSEGMENT_FLAG_SHORTCUT)) return Segment->fIndex;
	return -1;
}
