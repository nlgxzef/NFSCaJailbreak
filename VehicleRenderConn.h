#pragma once

#define VEHICLERENDERCONN_EVENT_PERFECTLAUNCH 2 // VehicleRenderConn::EventID
inline void*(__cdecl* VehicleRenderConn_Find)(unsigned int WorldID) = (void*(__cdecl*)(unsigned int))ADDR(0x74A9F0); // PC: 0x7BF5B0
inline void(__thiscall* VehicleRenderConn_HandleEvent)(void* RenderConn, int EventID) = (void(__thiscall*)(void*, int))ADDR(0x74AA20); // Only for cars drawn in detail (PC: 0x7BF5E0)

// --- Headlight views (PC eUpdateHeadlightViews) ---
// The headlight views (EVIEW_HEADLIGHT_P1/P2) look along a car's headlights to project the headlight texture onto the road.
// The arcade build's eUpdateHeadlightViews (0x6F0F80) lost the part that points them at cars, and with it AssignVehicleToHeadlight
// and VehicleRenderConn::AreHeadlightLightsOn: it only moves both views out of the world.
inline int(__thiscall* VehicleRenderConn_GetUsage)(void* VehicleRenderConn) = (int(__thiscall*)(void*))ADDR(0x73E300); // CarRenderUsage (PC: 0x7AE6F0)

// VehicleRenderConn (PC symbols, same on arcade)
#define VEHICLERENDERCONN_STATE 0x24        // int, 2 and up once the car's loaded (3 = can render)
#define VEHICLERENDERCONN_MATRIX 0x30       // bMatrix4*, the car's world matrix
#define VEHICLERENDERCONN_RENDER_INFO 0x40  // CarRenderInfo*
#define VEHICLERENDERCONN_HIDDEN 0x60       // bool
