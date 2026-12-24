#pragma once

struct eStreamingPack;

#define LOADEDSOLIDPACK_LOADING 1

struct LoadedSolidPack // PS3 layout
{
	LoadedSolidPack* Next;
	LoadedSolidPack* Prev;
	const char* Filename;
	eStreamingPack* pStreamingPack;
	void* pResourceFile;
	short NumInstances;
	char LoadState;
};
