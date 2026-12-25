// made by tools/sound.py: do not edit
#pragma once
#include <stdint.h>
// where it starts, how many words, the note it was made at, and if it loops
typedef struct { uint32_t off, len; uint8_t note, loop; } Snd;
#define SND_RATE 16384
static const Snd snd[] = {{0,8192,45,1},{32768,8192,53,1},{65536,8192,61,1},{98304,8192,69,1},{131072,4096,57,1},{147456,4096,69,1},{163840,7372,36,0},{193328,3276,36,0},{206432,12288,69,0},{255584,2293,60,0},{264756,3686,60,0},{279500,2867,60,0},{290968,1802,60,0},{298176,737,60,0},{301124,7372,60,0},{330612,4096,60,1},{346996,4096,60,1},{363380,983,60,0},{367312,1638,60,0},{373864,409,60,0},{375500,5734,60,0},{398436,655,60,0},{401056,2457,60,0},{410884,7372,60,0},{440372,2867,60,0}};
enum { S_BRASS = 0, S_LEAD = 4, S_BASS = 6, S_SLAP = 7, S_KEYS = 8, S_CLAV = 9, S_KICK = 10, S_SNARE = 11, S_BRUSH = 12, S_HAT = 13, S_RIDE = 14, S_ROLL = 15, S_GRIND = 16, S_POP = 17, S_LAND = 18, S_CLICK = 19, S_SLAM = 20, S_STEP = 21, S_WEB = 22, S_SPLASH = 23, S_SPRAY = 24 };
