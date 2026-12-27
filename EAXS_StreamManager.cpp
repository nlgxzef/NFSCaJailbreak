#include "stdafx.h"
#include "EAXS_StreamManager.h"

// Speech streams: PC's stream manager (sub_51BF00) creates 4 streams, stream 0 (16 voices, 0x80000 bytes) is for copspeech, stream 3 (8 voices, 0x80000 bytes) for ucap speech.
// GVR removed both (arcade streams 0 and 1 are PC's 1 and 2), so the speech modules have no stream and crash stopping it (sub_71F310).
// Create them as arcade streams 2 and 3 (the manager is enlarged to 4 slots in JailbreakStuff.h)
DWORD* EAXS_StreamManager_CreateStream(DWORD* StreamManager, int Voices, int BufferSize, int Index)
{
	DWORD* Stream = (DWORD*)GameMalloc(0x15C);
	if (!Stream) return nullptr;
	Stream[6] = (DWORD)-1;
	Stream[1] = 0;
	Stream[0] = ADDR(0x8B518C); // vtable
	EAXS_Stream_Init(Stream, StreamManager);
	EAXS_Stream_Create(Stream, Voices, 32, BufferSize, Index);
	return Stream;
}

void __fastcall EAXS_StreamManager_Setup_Hook(DWORD* StreamManager, void*, int Mode)
{
	StreamManager[7] = 0; // New slots, the constructor doesn't know them
	StreamManager[8] = 0;
	hb_EAXS_StreamManager_Setup.fun(StreamManager, Mode);

	if (Mode == 3) return; // PC: no speech streams in mode 3

	int SoundFlags = *(int*)_gSoundEnableFlags;
	if (SoundFlags & 0x20) EAXS_StreamManager_CreateStream(StreamManager, 16, 0x80000, 2); // PC: stream 0
	if (SoundFlags & 0x80) EAXS_StreamManager_CreateStream(StreamManager, 8, 0x80000, 3); // PC: stream 3
}
