#include "stdafx.h"
#include "MoviePlayer.h"
#include "Languages.h"
#include "ScreenPrintf.h"
#include "DebugLog.h"
#include "Settings.h"
#include "FEAnyMovieScreen.h"

// The movie stops like at its end: MenuScreen::NotificationMessage's movie done message stops the player and the state manager moves on,
// and the movie's sound state is cleared like FEManager::Update does when a movie ends.
static int FEAnyMovieScreen_EndMovie(void* Screen, void* Object, unsigned int Param1, unsigned int Param2)
{
	SetSoundControlState(false, SNDCTLSTATE_MOVIE, "movie_done");
	return hb_FEAnyMovieScreen_NotificationMessage(Screen, FEMESSAGE_MOVIE_DONE, Object, Param1, Param2);
}

// Movie stall: the RW movie's clock keeps running but the decoder stops giving frames (seen in the Angie and other career movies), the movie never ends.
static bool FEAnyMovieScreen_IsMovieStalled(MoviePlayer* Player)
{
	static RWMoviePlayer* LastMovie = nullptr;
	static unsigned int LastFrame = 0;
	static DWORD LastFrameTime = 0;

	RWMoviePlayer* Movie = Player ? Player->rwMoviePlayer : nullptr;
	DWORD Now = GetTickCount();
	if (!Movie || Player->fStatus != 5 || Player->mMoviePaused || Movie->mState != RWMOVIEPLAYER_STATE_PLAYING
		|| Movie != LastMovie || Movie->mLastRenderedFrame != LastFrame
		|| Movie->mGoalFrame <= Movie->mLastRenderedFrame + 1 || Movie->mLastRenderedFrame + 1 >= Movie->mTotalFrames)
	{
		LastMovie = Movie;
		LastFrame = Movie ? Movie->mLastRenderedFrame : 0;
		LastFrameTime = Now;
		return false;
	}
	if (Now - LastFrameTime < MOVIE_STALL_TIME) return false;

	DebugLog("Movie stalled: %s frame %u/%u, clock at frame %u, state %d, decoder %p, streams video %p data %p audio %p", (const char*)Player->mSettings + 0x18,
		Movie->mLastRenderedFrame, Movie->mTotalFrames, Movie->mGoalFrame, Movie->mState, Movie->mMovieDecoder, Movie->mVideoStream, Movie->mDataStream, Movie->mAudioStream);
	LastMovie = nullptr;
	return true;
}

// 0x5582D0 (FEAnyMovieScreen::NotificationMessage, vtable slot 0x8C1250)
// Skipping a movie is up to the state manager's accept handler, which some flows don't have (the career's boss movies): Accept, Back and Start end every movie.
// MovieStallFix ends a movie that stopped getting frames.
int __fastcall FEAnyMovieScreen_NotificationMessage_Hook(void* Screen, void*, unsigned int Message, void* Object, unsigned int Param1, unsigned int Param2)
{
	MoviePlayer* Player = *(MoviePlayer**)_gMoviePlayer;

	if (SkippableMovies && (Message == FEMESSAGE_PAD_ACCEPT || Message == FEMESSAGE_PAD_BACK || Message == FEMESSAGE_PAD_START))
	{
		if (MoviePlayer_IsPlaying(Player)) return FEAnyMovieScreen_EndMovie(Screen, Object, Param1, Param2);
		return 0; // The movie already ended, the screen is going away: no second skip into the next screen
	}

	int Result = hb_FEAnyMovieScreen_NotificationMessage(Screen, Message, Object, Param1, Param2);
	if (MovieStallFix && Message == FEMESSAGE_TICK && FEAnyMovieScreen_IsMovieStalled(Player))
		FEAnyMovieScreen_EndMovie(Screen, Object, Param1, Param2);
	return Result;
}
