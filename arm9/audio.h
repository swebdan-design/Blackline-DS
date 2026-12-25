#pragma once
#include <stdbool.h>
#include <stdint.h>
void audio_init(void);
void audio_tick(void);                  // every screen refresh, from the interrupt, so slow pictures never hold up the band
void audio_event(uint32_t ev);          // the EV_ bits from sim.h
extern int opt_music, opt_sound;        // 0-4
extern volatile bool audio_quiet;       // paused
extern char now_playing[24];
