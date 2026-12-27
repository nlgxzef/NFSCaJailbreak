#pragma once

// CAnimChooser::CompareFinishCamNIS (PC 0x45ABB0, GVR 0x4484B0): whether a finish camera fits the race. PC compares the camera's "won" attribute with the result,
// GVR only takes the losing ones (cmp byte ptr [edx+4], 0; jnz 0x44876B). edx: the camera's attribute layout
#define CANIMCHOOSER_COMPAREFINISHCAMNIS_WON ADDR(0x448688)

bool CAnimChooser_PlayerWon();
