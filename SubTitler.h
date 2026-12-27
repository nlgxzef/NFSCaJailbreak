#pragma once

#define SUBTITLER_LANGUAGE1 ADDR(0x553840) + 2 // cmp _CurrentLanguage, 0
#define SUBTITLER_LANGUAGE2 ADDR(0x5538AC) + 2

// SubTitler (PS3 symbols, same on PC and arcade)
#define SUBTITLER_ELAPSED_TIME 0x4  // float, seconds
#define SUBTITLER_TICKER 0x8        // unsigned int, bGetTicker when the time was last updated
#define SUBTITLER_PAUSED 0xC        // bool
#define SUBTITLER_DATA 0x14         // subtitle data, null without subtitles
