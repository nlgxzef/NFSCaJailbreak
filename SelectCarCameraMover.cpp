#include "stdafx.h"
#include "PhotoMode.h"
#include "ActionQueue.h"
#include "CarRenderInfo.h"
#include "DepthOfField.h"
#include "eViewPlatInfo.h"
#include "Settings.h"
#include "SelectCarCameraMover.h"
#include "VehicleRenderConn.h"

// The garage's car, or the player's in races and free roam
static bool IsShownCarLargeTraffic()
{
	FrontEndRenderingCar* Head = (FrontEndRenderingCar*)_FrontEndRenderingCarList;
	for (FrontEndRenderingCar* Car = Head->Next; Car && Car != Head; Car = Car->Next)
		if (CarRenderInfo_IsLargeTraffic(Car->RenderInfo)) return true;

	BYTE** Table = *(BYTE***)_VehicleRenderConnTable;
	int Count = *(int*)_VehicleRenderConnCount;
	for (int i = 0; i < Count; i++)
	{
		BYTE* Conn = Table[i];
		if (!Conn || *(int*)(Conn + VEHICLERENDERCONN_STATE) < 2 || VehicleRenderConn_GetUsage(Conn) != CARRENDERUSAGE_PLAYER) continue;
		if (CarRenderInfo_IsLargeTraffic(*(CarRenderInfo**)(Conn + VEHICLERENDERCONN_RENDER_INFO))) return true;
	}
	return false;
}

// 0x8AFDB0: GVR's zoom limit for large traffic vehicles, PC's for the rest
void __fastcall SelectCarCameraMover_Update_Hook(SelectCarCameraMover* Mover, void*, float Time)
{
	CameraRadiusMax = IsShownCarLargeTraffic() ? SELECTCARCAMERAMOVER_GVR_RADIUS_MAX : SELECTCARCAMERAMOVER_PC_RADIUS_MAX;
	hb_SelectCarCameraMover_Update.fun(Mover, Time);
}
