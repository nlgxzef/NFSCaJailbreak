#include "stdafx.h"
#include "eViewPlatInfo.h"
#include "Settings.h"
#include "RvmPip.h"
#include "HDReflections.h"
#include "Camera.h"
#include "CarRenderInfo.h"
#include "VehicleRenderConn.h"

// --- FOV (Hor+, scaling) ---
eView* CurrentProjectionView;

// 0x6DD9AA (eRenderFrame, eViewPlatInfo::Update)
void __fastcall eViewPlatInfo_Update_Hook(void* ViewPlatInfo, void*, eView* View, float NearZ, float FarZ, int Arg4, char Arg5)
{
	CurrentProjectionView = View;
	if (FarZ == 0.0f) FarZ = HDReflections_GetCubemapFarZ(View->ID); // 0 = the camera's
	hb_eViewPlatInfo_Update.fun(ViewPlatInfo, View, NearZ, FarZ, Arg4, Arg5);
	CurrentProjectionView = NULL;
}

void __stdcall UpdateProjMatrix_Hook(float* Matrix, float ProjW, float ProjH, float NearZ, float FarZ)
{
	if (CurrentProjectionView)
	{
		int ViewType = CurrentProjectionView->ID;
		int Width = *(int*)_BackBufferWidth;
		int Height = *(int*)_BackBufferHeight;

		// The headlight views have a fixed aspect ratio (render targets)
		bool HeadlightView = ViewType == EVIEW_HEADLIGHT_P1 || ViewType == EVIEW_HEADLIGHT_P2;
		if (HDReflections && HDR.AlignmentFix && HDReflections_IsCubemapView(ViewType))
		{
			// The sides only line up with exactly 90 degrees both ways.
			ProjW = ProjH = 1.0f;
		}
		else if (HDReflections_IsCubemapView(ViewType)) {} // Always square, the game's projection whatever the screen's shape is
		else if (!HeadlightView && Width > 0 && Height > 0 && ProjW > 0.0f && ProjH > 0.0f)
		{
			float Aspect = (float)Width / (float)Height;
			float Stretch = ProjW * Aspect / ProjH; // 1 = pixel perfect

			// The PiP's quad keeps its HUD shape (RvmPip.cpp), not the screen's: its picture gets the quad's aspect ratio
			float ViewAspect = Aspect;
			if (ViewType == EVIEW_PLAYER1_PIP && RearViewMirrorAndPIP) ViewAspect = RvmPip_GetPipAspect();

			if (FixFOV)
			{
				bool PlayerView = ViewType == 1 || ViewType == 2 || ViewType == 4 || ViewType == 5;
				float VerticalScale = 3.0f / 4.0f;
				if (PlayerView) VerticalScale /= *(float*)_PlayerViewVerticalFOVScale;

				// The game's projection on 4:3 (the horizontal FOV doesn't change with the aspect ratio)
				float HalfFOV = atanf(1.0f / ProjW);
				float ProjH43 = 1.0f / tanf(HalfFOV * VerticalScale);
				Stretch = ProjW * (4.0f / 3.0f) / ProjH43;
				ProjH = ProjH43;
			}

			ProjW = ProjH / ViewAspect;
			if (FOVScaling == FOVSCALING_ORIGINAL) ProjW *= Stretch;
		}
	}

	hb_UpdateProjMatrix.fun(Matrix, ProjW, ProjH, NearZ, FarZ);
}

// --- Headlight views ---

// VehicleRenderConn::AreHeadlightLightsOn (PC 0x7AE710, not in the arcade build)
static bool AreHeadlightLightsOn(BYTE* VehicleRenderConn)
{
	BYTE* RenderInfo = *(BYTE**)(VehicleRenderConn + VEHICLERENDERCONN_RENDER_INFO);
	if (!RenderInfo) return false;
	unsigned int LightState = *(unsigned int*)(RenderInfo + CARRENDERINFO_LIGHT_STATE);
	return (LightState & 1) && (LightState & 2);
}

// AssignVehicleToHeadlight (PC 0x74A380, not in the arcade build): look along the car, from a bit below it
static void AssignVehicleToHeadlight(BYTE* VehicleRenderConn, BYTE* HeadlightView)
{
	BYTE* Camera = *(BYTE**)(HeadlightView + EVIEW_CAMERA);
	const float* CarMatrix = *(float**)(VehicleRenderConn + VEHICLERENDERCONN_MATRIX);
	if (!Camera || !CarMatrix) return;

	const float Down = -0.3f; // PC: flt_9EA550
	float Up[3] = { CarMatrix[8], CarMatrix[9], CarMatrix[10] };
	float Eye[3], Target[3];
	for (int i = 0; i < 3; i++)
	{
		Eye[i] = CarMatrix[12 + i] + Up[i] * Down;
		Target[i] = Eye[i] + CarMatrix[i]; // Forward
	}

	float Matrix[16];
	eCreateLookAtMatrix(Matrix, Eye, Target, Up);
	Camera_SetCameraMatrix(Camera, Matrix, 0.0f);

	bool StopUpdating = *(bool*)_Camera_StopUpdating;
	if (!StopUpdating)
	{
		*(int*)(Camera + CAMERA_DIRTY_2E0) = 0;
		*(int*)(Camera + CAMERA_DIRTY_C4) = 0;
	}
	*(float*)(Camera + CAMERA_NEAR_Z) = 1.0f;
	*(float*)(Camera + CAMERA_FAR_Z) = 100.0f;
	if (!StopUpdating) *(unsigned short*)(Camera + CAMERA_FOV) = 0x390A;
}

// s_HeadlightColours (PC 0xB4BE50, PS3 symbols): the colour of the car each headlight view follows
float HeadlightColours[2][4];

// AssignHeadlightColour (PC 0x73FA00 and PS3, not in the arcade build): every nibble of the ABGR colour as a float, like PC and PS3
static void AssignHeadlightColour(BYTE* VehicleRenderConn, unsigned int HeadlightIndex)
{
	BYTE* RenderInfo = *(BYTE**)(VehicleRenderConn + VEHICLERENDERCONN_RENDER_INFO);
	unsigned int ABGR = *(unsigned int*)(RenderInfo + CARRENDERINFO_HEADLIGHT_COLOUR); // VehicleRenderConn::GetHeadlightColour
	for (int i = 0; i < 4; i++) HeadlightColours[HeadlightIndex][i] = (float)((ABGR >> (8 * i)) & 0xF);
}

// AssignVehicleToHeadlight and AssignHeadlightColour, as eUpdateHeadlightViews calls them
static void AssignHeadlight(BYTE* VehicleRenderConn, BYTE* HeadlightView, unsigned int HeadlightIndex)
{
	AssignVehicleToHeadlight(VehicleRenderConn, HeadlightView);
	AssignHeadlightColour(VehicleRenderConn, HeadlightIndex);
}

// 0x6DD98B (eRenderFrame, call eUpdateHeadlightViews): PC's version.
// The player's cars with their headlights on get the two views first, then up to two AI racers ([Display] HeadlightViews 2: one, 3: two;
// the AI racer's view makes the arcade flicker); views left over go out of the world.
void eUpdateHeadlightViews()
{
	BYTE* Views[2] = { (BYTE*)_Player1HeadlightView, (BYTE*)_Player2HeadlightView };
	BYTE* AIRacers[2] = {};
	unsigned int NumViews = 0;

	BYTE** Table = *(BYTE***)_VehicleRenderConnTable;
	int Count = *(int*)_VehicleRenderConnCount;
	for (int i = 0; i < Count && NumViews < 2; i++)
	{
		BYTE* Conn = Table[i];
		if (*(int*)(Conn + VEHICLERENDERCONN_STATE) < 2 || *(bool*)(Conn + VEHICLERENDERCONN_HIDDEN)) continue;
		if (!AreHeadlightLightsOn(Conn)) continue;

		int Usage = VehicleRenderConn_GetUsage(Conn);
		if (Usage == CARRENDERUSAGE_PLAYER)
		{
			AssignHeadlight(Conn, Views[NumViews], NumViews);
			NumViews++;
		}
		else if (Usage == CARRENDERUSAGE_AI_RACER && HeadlightViews >= HEADLIGHTVIEWS_ONE_AI)
		{
			if (!AIRacers[0]) AIRacers[0] = Conn;
			else if (!AIRacers[1]) AIRacers[1] = Conn;
		}
	}
	int MaxAIRacers = HeadlightViews == HEADLIGHTVIEWS_PC ? 2 : 1;
	for (int i = 0; i < MaxAIRacers && NumViews < 2 && AIRacers[i]; i++)
	{
		AssignHeadlight(AIRacers[i], Views[NumViews], NumViews);
		NumViews++;
	}

	for (unsigned int i = NumViews; i < 2; i++)
	{
		BYTE* Camera = *(BYTE**)(Views[i] + EVIEW_CAMERA);
		if (!Camera) continue;
		float Matrix[16] = {};
		Matrix[15] = -10000.0f;
		Camera_SetCameraMatrix(Camera, Matrix, 0.0f);
		float* Position = (float*)(Camera + CAMERA_POSITION_X);
		Position[0] = Position[1] = Position[2] = -10000.0f;
	}
}
