#pragma once

// PS3 symbols, same layout on PC and Arcade (only the start)
struct eView
{
	void* PlatInfo; // eViewPlatInterface
	char* Name;
	int ID; // 1, 2, 4, 5 are player views, 9 and 10 render targets
	char Active;
	char LetterBox;
	char pad0;
	char pad1;
	float H;
	float NearZ;
	float FarZ;
	float FovBias;
	float FovDegrees;
};

static_assert(offsetof(eView, ID) == 8);

// eView and Camera (PC symbols, same on arcade)
#define EVIEW_CAMERA 0x40                   // Camera*

#define EVIEW_SIZE 0x80
