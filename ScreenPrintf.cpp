#include "stdafx.h"
#include "ScreenPrintf.h"
#include "Settings.h"
#include "GlobalVariables.h"
#include "WidescreenHUD.h"
#include "Interfaces.h"
#include "GRaceStatus.h"
#include "DebugLog.h"
#include "Attrib.h"
#include "CameraMover.h"
#include "DALManager.h"
#include "DebugVehicleSelection.h"
#include "FEPackageManager.h"
#include "SubTitler.h"
#include "TrackStreamer.h"

ScreenPrintItem ScreenPrintItemTable[SCREENPRINTF_ITEM_COUNT];
unsigned int LastResetTicker; // Stands in for PS3's RealTimeElapsed, which the arcade build doesn't keep

static ScreenPrintItem* GetUnusedScreenPrintItem()
{
	for (auto& Item : ScreenPrintItemTable)
	{
		if (Item.Lifetime < 0.0f) return &Item;
	}
	return nullptr;
}

static ScreenPrintItem* GetScreenPrintItemAtLocation(int X, int Y)
{
	for (auto& Item : ScreenPrintItemTable)
	{
		if (Item.PosX == X && Item.PosY == Y) return &Item;
	}
	return nullptr;
}

// FE::Object::SetVisibility (PS3; inlined on PC and arcade)
void SetObjectVisibility(FEObject* Object, bool Visible)
{
	if (!Object) return;
	if (Visible) Object->Flags &= ~1u;
	else Object->Flags |= 1u;
	Object->Flags |= 0x2400000; // Dirty
}

// ScreenPrintf(int, int, float, unsigned int, const char*, char*&) (PS3)
// Duration 0 shows the text for one frame (a new item each call), other durations update the item at the same location.
static void ScreenPrintfV(int X, int Y, float Duration, unsigned int Color, const char* Format, va_list Args, bool WidescreenMove = true)
{
	if (!DoScreenPrintf) return;

	// Widescreen: the sides go outwards like the HUD (PS3 moves 120 units, the HUD's widescreen scale fits it to the screen)
	int Widescreen = 0;
	DALManager_GetInt((void*)_gTheDALManager, DAL_OPTIONS_WIDESCREEN, &Widescreen, -1, -1, -1);
	if (Widescreen && WidescreenMove)
	{
		int Move = (int)(HUD_WIDESCREEN_MOVE * GetWidescreenHUDScale());
		if (X < -10) X -= Move;
		else if (X > 10) X += Move;
	}

	ScreenPrintItem* Item = Duration != 0.0f ? GetScreenPrintItemAtLocation(X, Y) : nullptr;
	if (!Item) Item = GetUnusedScreenPrintItem();
	if (!Item) return;

	Item->Lifetime = Duration;
	Item->PosX = (short)X;
	Item->PosY = (short)Y;

	FEString* String = Item->pFEString;
	if (!String) return;

	char Text[512];
	vsnprintf(Text, sizeof(Text), Format, Args);

	FEColor ObjectColor;
	FEColor_FEColor(&ObjectColor, Color);
	FEObject_SetColor(String, &ObjectColor, false);
	SetFEStringBufferLength(String, (int)strlen(Text) + 1);
	FEPrintfObject(String, "%s", Text);
	FE_Object_SetTopLeft(String, (float)X, (float)Y);
	SetObjectVisibility(String, true);
}

int ScreenPrintf(int X, int Y, float Duration, unsigned int Color, const char* Format, ...)
{
	va_list Args;
	va_start(Args, Format);
	ScreenPrintfV(X, Y, Duration, Color, Format, Args);
	va_end(Args);
	return 0;
}

int ScreenPrintf(int X, int Y, unsigned int Color, const char* Format, ...)
{
	va_list Args;
	va_start(Args, Format);
	ScreenPrintfV(X, Y, 0.0f, Color, Format, Args);
	va_end(Args);
	return 0;
}

int ScreenPrintf(int X, int Y, float Duration, const char* Format, ...)
{
	va_list Args;
	va_start(Args, Format);
	ScreenPrintfV(X, Y, Duration, SCREENPRINTF_COLOR, Format, Args);
	va_end(Args);
	return 0;
}

int ScreenPrintf(int X, int Y, const char* Format, ...)
{
	va_list Args;
	va_start(Args, Format);
	ScreenPrintfV(X, Y, 0.0f, SCREENPRINTF_COLOR, Format, Args);
	va_end(Args);
	return 0;
}

static void ScreenPrintfNoWidescreenMove(int X, int Y, unsigned int Color, const char* Format, ...)
{
	va_list Args;
	va_start(Args, Format);
	ScreenPrintfV(X, Y, 0.0f, Color, Format, Args, false);
	va_end(Args);
}

// WidescreenMove false keeps a line that starts near the center where it is, so a long line isn't cut at the right edge
static void ScreenShadowPrintfV(int X, int Y, bool WidescreenMove, const char* Format, va_list Args)
{
	char Text[512];
	vsnprintf(Text, sizeof(Text), Format, Args);
	if (WidescreenMove)
	{
		ScreenPrintf(X + 1, Y + 1, SCREENPRINTF_SHADOW_COLOR, "%s", Text);
		ScreenPrintf(X, Y, SCREENPRINTF_COLOR, "%s", Text);
	}
	else
	{
		ScreenPrintfNoWidescreenMove(X + 1, Y + 1, SCREENPRINTF_SHADOW_COLOR, "%s", Text);
		ScreenPrintfNoWidescreenMove(X, Y, SCREENPRINTF_COLOR, "%s", Text);
	}
}

int ScreenShadowPrintf(int X, int Y, const char* Format, ...)
{
	va_list Args;
	va_start(Args, Format);
	ScreenShadowPrintfV(X, Y, true, Format, Args);
	va_end(Args);
	return 0;
}

int ScreenShadowPrintfNoWidescreenMove(int X, int Y, const char* Format, ...)
{
	va_list Args;
	va_start(Args, Format);
	ScreenShadowPrintfV(X, Y, false, Format, Args);
	va_end(Args);
	return 0;
}

void CancelScreenPrintf(int X, int Y)
{
	ScreenPrintf(X, Y, -1.0f, "");
}

// InitScreenPrintf (PS3): push ScreenPrintf.fng for good and collect its SCREENPRINTF<n> strings
static void InitScreenPrintf()
{
	for (auto& Item : ScreenPrintItemTable)
	{
		Item.pFEString = nullptr;
		Item.PosX = Item.PosY = 0;
		Item.Lifetime = -1.0f;
	}

	void* FEng = *(void**)_cFEng;
	if (!FEng) return;
	cFEng_PushNoControlPackage(FEng, SCREENPRINTF_PACKAGE, FE_PACKAGE_PRIORITY_CLOSEST);

	// FEPackageManager::SetUseIdleList and SetPermanent (inlined in the arcade build)
	void* PackageManager = *(void**)_FEPackageManager;
	BYTE* PackageData = PackageManager ? (BYTE*)FEPackageManager_FindPackage(PackageManager, SCREENPRINTF_PACKAGE) : nullptr;
	if (PackageData)
	{
		*(short*)(PackageData + FEPACKAGEDATA_USE_IDLE_LIST) = 1;
		*(short*)(PackageData + FEPACKAGEDATA_IS_PERMANENT) = 1;
	}

	for (int i = 0; i < SCREENPRINTF_ITEM_COUNT; i++)
	{
		char Name[32];
		sprintf_s(Name, "SCREENPRINTF%d", i);
		FEString* String = FE_String_FindString(SCREENPRINTF_PACKAGE, FEHashUpper(Name));
		ScreenPrintItemTable[i].pFEString = String;
		if (!String) continue;
		SetObjectVisibility(String, false);
		String->Flags |= 0x800;
	}

	LastResetTicker = bGetTicker();
}

// 0x652B53 (InitializeEverything, call UnloadFrontEndVault): PS3 calls InitScreenPrintf there, after the front end is set up
void InitializeEverything_UnloadFrontEndVault_Hook()
{
	InitScreenPrintf();
	hb_InitializeEverything_UnloadFrontEndVault.fun();
}

// FormationType names (PS3 GetFormationStr)
static const char* GetFormationName(int Formation)
{
	switch (Formation)
	{
	case 1: return "PIT";
	case 2: return "BOX_IN";
	case 3: return "ROLLING_BLOCK";
	case 4: return "FOLLOW";
	case 5: return "HELI_PURSUIT";
	case 6: return "HERD";
	case 7: return "STAGGER_FOLLOW";
	default: return "NONE";
	}
}

// SubTitler::PrintMovieTime (PS3, from SubTitler::Update while a subtitled movie plays): the movie's time from the subtitler, as a Timer
static void PrintMovieTime()
{
	BYTE* SubTitler = *(BYTE**)_SubTitler;
	if (!SubTitler || !*(void**)(SubTitler + SUBTITLER_DATA) || !*(unsigned int*)(SubTitler + SUBTITLER_TICKER)) return;

	// SubTitler::GetElapsedTime without updating the subtitler
	float MovieTime = *(float*)(SubTitler + SUBTITLER_ELAPSED_TIME);
	if (!*(bool*)(SubTitler + SUBTITLER_PAUSED)) MovieTime += bGetTickerDifference(*(unsigned int*)(SubTitler + SUBTITLER_TICKER), bGetTicker()) * 0.001f;

	int Timer = (int)(MovieTime * 4000.0f + 0.5f); // Timer ticks
	char Text[64] = "";
	Timer_PrintToString(&Timer, Text, 0);
	ScreenPrintf(0, -220, "TIME : %s", Text);
}

NISTextInfo NISText;

// Every drawn frame, until the scene hasn't updated for a moment
static void NISPrintf()
{
	if (!NISText.Ticker || bGetTickerDifference(NISText.Ticker, bGetTicker()) > NIS_TEXT_TIMEOUT) return;
	ScreenPrintf(-300, -185, "%s", NISText.Time);
	ScreenPrintf(-300, -165, "%s", NISText.Scene);
	ScreenPrintf(-300, -145, "%s", NISText.CameraTrack);
	ScreenPrintf(-300, -125, "%s", NISText.Description);
}

// DebugMenu::PursuitPrintf (PS3, while the debug menu's pursuit printf is on).
// PS3's AI code sets its state: PURSUIT when a pursuit or formation starts, IDLE when a formation ends, the formation only from the debug menu.
// Here it's read from the player's pursuit: PURSUIT while one is on (SEARCHING in cool down, PS3 has the state but never sets it)
// and the formation that's active. Nothing is printed without a pursuit (PS3 prints IDLE and the last pursuit's level).
static void PursuitPrintf()
{
	void* Pursuit = nullptr;
	void* Perpetrator = nullptr;
	GManager_GetPlayerPursuitInterfaces(&Pursuit, &Perpetrator);
	if (!Pursuit) return;

	BYTE* P = (BYTE*)Pursuit;
	int PursuitLevel = *(int*)(P + AIPURSUIT_CURRENT_PURSUIT_LEVEL);
	int Formation = *(void**)(P + AIPURSUIT_FORMATION) ? *(int*)(P + AIPURSUIT_ACTIVE_FORMATION) : 0;
	const char* State = *(int*)(P + AIPURSUIT_PURSUIT_STATUS) == PS_COOL_DOWN ? "SEARCHING" : "PURSUIT";
	ScreenPrintf(-300, -115, "Pursuit: %s - %d", State, PursuitLevel);
	ScreenPrintf(-300, -100, "Formation: %s", GetFormationName(Formation));
}

// The camera mover in use (View 1's first), null without one
static CameraMover* GetCameraMover()
{
	BYTE* Node = *(BYTE**)_View1_CameraMoverList;
	return Node != (BYTE*)_View1_CameraMoverList && Node > (BYTE*)CAMERAMOVER_NODE ? (CameraMover*)(Node - CAMERAMOVER_NODE) : nullptr; // Empty list: the head points at itself
}

// 0x640040 (Main_DisplayFrame, tail jmp nullsub_3): PS3 calls DisplayDebugScreenPrints there, after eDisplayFrame
// Not ported: online, poly count, road (walk path) and F30 lines, the PS3 debug menu and world prints; from other functions, the sound engine's
// (volumes, EA Trax, traffic sounds, mixer CPU), file stats, clutch, "pursuingleader", milestone values and soak timer. The vehicle selection prints come from ProStreet.
void Main_DisplayFrame_DisplayDebugScreenPrints()
{
	if (!DoScreenPrintf) return;

	const char* BuildVersionFullName = (const char*)_BuildVersionFullName;
	if (BuildVersionFullName[0]) ScreenPrintf(-315, -235, SCREENPRINTF_COLOR, "%s", BuildVersionFullName);

	// Frame times, updated every 8 frames.
	// PS3: C is the frame time and G the GPU (VIF) time, both less the wait for the buffer swap, F the lower of their frame rates.
	// PC and arcade have no GPU time or swap wait: G is the render time (eDisplayFrame).
	if (ScreenPrintfFrameRate)
	{
		static unsigned int Frames;
		static float PreviousCpuFrameTime, PreviousGpuFrameTime, PreviousCpuFrameRate, PreviousGpuFrameRate;
		float CpuTime = bGetTickerDifference(*(unsigned int*)_FrameTimingStartTime, *(unsigned int*)_FrameTimingEndTime);
		float GpuTime = bGetTickerDifference(*(unsigned int*)_RenderTimingStart, *(unsigned int*)_RenderTimingEnd);
		float CpuRate;
		if (CpuTime >= 0.1f) CpuRate = 1000.0f / CpuTime;
		else
		{
			CpuTime = 0.1f;
			CpuRate = 10000.0f;
		}
		float GpuRate = GpuTime > 0.1f ? 1000.0f / GpuTime : 0.0f;
		if ((Frames++ & 7) == 0)
		{
			PreviousCpuFrameTime = CpuTime;
			PreviousGpuFrameTime = GpuTime;
			PreviousCpuFrameRate = CpuRate;
			PreviousGpuFrameRate = GpuRate < 1.0f ? CpuRate : GpuRate;
		}
		ScreenPrintf(-300, -30, SCREENPRINTF_COLOR, "C: %.2f ms", PreviousCpuFrameTime);
		if (PreviousGpuFrameTime != 0.0f) ScreenPrintf(-200, -30, SCREENPRINTF_COLOR, "G: %.2fms", PreviousGpuFrameTime);
		ScreenPrintf(-300, -15, SCREENPRINTF_COLOR, "F: %.2f fps", min(PreviousCpuFrameRate, PreviousGpuFrameRate));
	}

	// Camera position in world space and the event ID (PS3: the camera of View 1's first camera mover, once the world is loaded)
	if (ScreenPrintfPosition)
	{
		CameraMover* Mover = GetCameraMover();
		if (Mover && Mover->pCamera)
		{
			float* Position = Mover->pCamera->CurrentKey.Position;
			const char* EventID = "";
			GRaceStatus* RaceStatus = GetRaceStatus();
			if (RaceStatus && RaceStatus->mRaceParms)
			{
				const char* ID = GRaceParameters_GetEventID(RaceStatus->mRaceParms);
				if (ID) EventID = ID;
			}
			ScreenPrintf(-300, 15, "(%.0f,%.0f,%.0f) %s", Position[0], Position[1], Position[2], EventID);
		}
	}

	// Changelist outside races, track streamer memory while racing, main and fast memory
	if (ScreenPrintfMemory)
	{
		bool Racing = *(int*)_GameFlowManagerState == GAMEFLOW_STATE_RACING;
		if (!Racing) ScreenPrintf(-300, 30, "CL %s", (const char*)_BuildVersionChangelistName);
		else
		{
			BYTE* TrackStreamer = (BYTE*)_TheTrackStreamer;
			char Backlog[16] = "";
			float LoadingBacklog = *(float*)(TrackStreamer + TRACKSTREAMER_LOADING_BACKLOG);
			if (LoadingBacklog > 0.0f) sprintf_s(Backlog, " %3.1f", LoadingBacklog);
			char ZoneName[9] = {};
			memcpy(ZoneName, TrackStreamer + TRACKSTREAMER_CURRENT_ZONE_NAME, 8);
			int PoolSize = TrackStreamer_GetMemoryPoolSize(TrackStreamer);
			int Free = bCountFreeMemory(TRACKSTREAMER_MEMORY_POOL);
			ScreenPrintf(-300, 30, "TS = %d / %dM %s%s%s", (PoolSize - Free) / 0x100000, PoolSize / 0x100000, ZoneName, Backlog,
				*(bool*)(TrackStreamer + TRACKSTREAMER_CURRENT_ZONE_OUT_OF_MEMORY) ? " ** No Mem **" : "");
		}

		BYTE* FastMem = (BYTE*)_gFastMem;
		int FastFree = *(unsigned int*)(FastMem + FASTMEM_BYTES) - *(unsigned int*)(FastMem + FASTMEM_USED);
		// Main: PS3's main pool (0) has a fixed size, so its free count is all the memory left for main allocations.
		// PC and arcade start "Main Pool" empty and grow it with malloc'd chunks of at least 100 KB (bMalloc, 0x45A5A0), so its free count is only
		// what's left in those chunks: add what malloc can still get, the game's free address space (the limit for a 32-bit game).
		MEMORYSTATUSEX Status = { sizeof(Status) };
		long long MainFreeBytes = (long long)bCountFreeMemory(0) + (GlobalMemoryStatusEx(&Status) ? (long long)Status.ullAvailVirtual : 0);
		int MainFree = (int)(MainFreeBytes / 1024 / 1024);
		ScreenPrintf(-300, 45, "Main = %d%s  Fast = %dK", MainFree, "M", FastFree / 1024);
	}

	// FEManager::Update (PS3): the FE package that has control
	if (ScreenPrintfFEPackage)
	{
		void* FEng = *(void**)_cFEng;
		FEPackage* Package = FEng ? (FEPackage*)cFEng_FindPackageWithControl(FEng) : nullptr;
		if (Package && Package->name) ScreenPrintf(-300, 75, "%s", Package->name);
	}

	// DebugWorldCameraMover::Update (PS3 0xD54A0), printed here so it doesn't flicker when the camera updates less often than the screen
	if (ScreenPrintfDebugCamera)
	{
		CameraMover* Mover = GetCameraMover();
		if (Mover && Mover->Type == CM_DEBUG_WORLD) ScreenPrintf(70, 170, "Debug World Camera");
	}

	if (ScreenPrintfMovieTime) PrintMovieTime();
	if (ScreenPrintfNIS) NISPrintf();
	if (ScreenPrintfPursuit) PursuitPrintf();
	if (ScreenPrintfVehicleSurface) DebugVehicleSelection_DebugDisplay();
}
