#pragma once

#include "Attrib.h"

void DebugVehicleSelection_DebugDisplay();

extern char CollisionObject[64];

extern char CollisionSurface[64];

const char* GetSurfaceName(AttribInstance& Surface);
