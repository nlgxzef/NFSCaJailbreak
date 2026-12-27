#pragma once

#include "InGameFunctions.h"

#define _PhotoModeMouseDragging ADDR(0xAE7B70) // bool

// GameActionID (PS3 names unknown), as FeGarageMain and PS3's photo mode use them. 41-44 are the same directions on the second stick or the keys
#define ACTION_FE_CAMERA_ALT_FIRST 41
#define ACTION_FE_CAMERA_ALT_LAST 44
#define ACTION_FE_CAMERA_UP 45
#define ACTION_FE_CAMERA_DOWN 46
#define ACTION_FE_CAMERA_RIGHT 47
#define ACTION_FE_CAMERA_LEFT 48
#define ACTION_FE_CAMERA_ZOOM_OUT 59 // Left trigger
#define ACTION_FE_CAMERA_ZOOM_IN 60 // Right trigger
#define PHOTOMODE_ZOOM_SPEED 0.25f // 0x529090, 0x529100

struct SelectCarCameraMover;

void PhotoMode_Install();

extern float CameraRadiusMax;
