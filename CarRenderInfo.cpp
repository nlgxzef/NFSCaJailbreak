#include "stdafx.h"
#include "CarRenderInfo.h"

bool CarRenderInfo_IsLargeTraffic(CarRenderInfo* RenderInfo)
{
	if (!RenderInfo || !RenderInfo->pCarTypeInfo) return false;

	CarTypeInfo* CarType = RenderInfo->pCarTypeInfo;
	if (CarType->UsageType != CAR_USAGE_TYPE_TRAFFIC) return false;
	if (CarType->CarMemTypeHash == bStringHash("BigTraffic") || CarType->CarMemTypeHash == bStringHash("HugeTraffic")) return true;
	return RenderInfo->AABBMax[0] - RenderInfo->AABBMin[0] > LARGE_TRAFFIC_MIN_LENGTH;
}
