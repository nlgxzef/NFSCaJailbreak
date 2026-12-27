#pragma once

#include "InGameFunctions.h"
#include "Defines.h"
#include "Languages.h"

int __fastcall MovieRenderableOperations_ReleaseBuffers(DWORD* RenderableOperations, void*, DWORD* Renderable);

inline void*(*GetSoundSystem)() = (void*(*)())ADDR(0x796220); // rw::audio::core::System (gSoundSystem), made by RWAudioCoreWrapper::Initialize when the sound is on

// rw::movie::MoviePlayer (PS3 symbols, PC and Arcade layout: PS3 has 0x14 more bytes of preload resources before mState)
struct RWMoviePlayer
{
	BYTE pad0[0xB4];
	unsigned int mTotalFrames;       // 0xB4
	BYTE pad1[0x40];
	unsigned int mLastRenderedFrame; // 0xF8
	unsigned int mGoalFrame;         // 0xFC: the frame the movie clock wants
	BYTE pad2[0x1C];
	void* mMovieDecoder;             // 0x11C: rw::movie::MovieDecoder*, decodes on its own thread
	BYTE pad3[0x3C];
	void* mVideoStream;              // 0x15C: rw::core::filesys::Stream*
	void* mDataStream;               // 0x160
	BYTE pad4[0x1C];
	void* mAudioStream;              // 0x180
	BYTE pad5[0x48];
	int mState;                      // 0x1CC: 2 starting, 3 and 4 playing, 5 and 6 finished
};
static_assert(offsetof(RWMoviePlayer, mTotalFrames) == 0xB4);
static_assert(offsetof(RWMoviePlayer, mLastRenderedFrame) == 0xF8);
static_assert(offsetof(RWMoviePlayer, mMovieDecoder) == 0x11C);
static_assert(offsetof(RWMoviePlayer, mVideoStream) == 0x15C);
static_assert(offsetof(RWMoviePlayer, mAudioStream) == 0x180);
static_assert(offsetof(RWMoviePlayer, mState) == 0x1CC);

#define RWMOVIEPLAYER_STATE_PLAYING 3

// MoviePlayer (PS3 symbols, same layout on PC and Arcade), gMoviePlayer (_gMoviePlayer)
struct MoviePlayer
{
	void* vtable;                    // IUnplugErrorAllowable
	BYTE mSettings[0x118];           // MoviePlayer::Settings (filename at +0x18)
	unsigned int fCurFrameNum;       // 0x11C
	int fStatus;                     // 0x120: 3, 4 and 5 playing (sub_4F1000), FEManager::Update moves it to fLiveStatus
	int fLiveStatus;                 // 0x124: set to 0 when the RW movie finishes (sub_5374C0)
	unsigned int mTicker;
	bool mTickerFirstTime;
	bool mMoviePaused;               // 0x12D
	int mili_seconds;
	int seconds;
	int minutes;
	float milliseconds;
	float prevMilliseconds;
	RWMoviePlayer* rwMoviePlayer;    // 0x144
};
static_assert(offsetof(MoviePlayer, fStatus) == 0x120);
static_assert(offsetof(MoviePlayer, mMoviePaused) == 0x12D);
static_assert(offsetof(MoviePlayer, rwMoviePlayer) == 0x144);

inline bool MoviePlayer_IsPlaying(MoviePlayer* Player) { return Player && Player->fStatus >= 3 && Player->fStatus <= 5; } // sub_4F1000

#define FEMESSAGE_PAD_ACCEPT 0x406415E3 // FEngine::ProcessPadsForPackage pad messages (0x9D32A8)
#define FEMESSAGE_PAD_BACK 0x911AB364
#define FEMESSAGE_PAD_START 0xB5AF2461
#define FEMESSAGE_TICK 0xC98356BA // FEManager::Update, every frame
#define FEMESSAGE_MOVIE_DONE 0xC3960EB9 // MenuScreen::NotificationMessage: stops the movie, the state manager moves on (FEngMovieStarter sends it for a missing movie)
#define SNDCTLSTATE_MOVIE 1
#define MOVIE_STALL_TIME 3000 // Milliseconds without a new movie frame while the clock runs
inline void(__cdecl* SetSoundControlState)(bool On, int State, const char* Reason) = (void(__cdecl*)(bool, int, const char*))ADDR(0x4D2E20);

// GetMovieFileName (0x52E960): MOVIES\<Movie>_<Language>_<ntsc or pal>.vp6
#define GETMOVIEFILENAME_SNPRINTF ADDR(0x52E9C3)
int __cdecl GetMovieFileName_SNPrintf_Hook(char* Buffer, int Size, const char* Format, const char* Folder, const char* Prefix, const char* Movie, const char* Language, const char* Region, const char* Extension);

inline int(__thiscall* MoviePlayer_Play)(void* MoviePlayer) = (int(__thiscall*)(void*))ADDR(0x53EB20); // (0x595210)

// MoviePlayer (PS3 symbols, same on PC and arcade)
#define MOVIEPLAYER_FILENAME 0x1C   // mSettings.filename, char[256]
#define MOVIEPLAYER_PAUSED 0x12D    // mMoviePaused

inline injector::hook_back<decltype(MoviePlayer_Play)> hb_MoviePlayer_Play;
int __fastcall MoviePlayer_Play_Hook(void* MoviePlayer, void*);

// 0x562B00 (MoviePlayer::Play, 1 reference)
inline const GameAddress MoviePlayer_Play_Calls[] =
{
	0x562B00,
};
