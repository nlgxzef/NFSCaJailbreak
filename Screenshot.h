#pragma once

// --- Screenshots ([Misc] ScreenshotLocation, ScreenshotFormat) ---

#define SAVESCREENSHOT ADDR(0x6C6270) // SaveScreenshot(const char* Prefix): Prefix (0xA78C90, empty) + nfscarbon%03d.jpg, the first free number, D3DXSaveSurfaceToFileA of the back buffer
#define _ScreenshotSurface ADDR(0xA78E60) // IDirect3DSurface9*

inline HRESULT(__stdcall* D3DXSaveSurfaceToFileA_Game)(const char* DestFile, int DestFormat, void* SrcSurface, const void* SrcPalette, const RECT* SrcRect) = (HRESULT(__stdcall*)(const char*, int, void*, const void*, const RECT*))ADDR(0x796BE2);

int __cdecl SaveScreenshot_Hook(const char* Prefix);
