// The band. It plays by itself, and it listens: pushing brings in the drums, air thins it out, a grind holds the brass,
// a clean landing moves to the next chord, and a slam leaves one low note.
#include <nds.h>
#include <string.h>
#include "audio.h"
#include "sim.h"
#include "snd.h"
#include "snd_bin.h"
#include "../shared.h"
int opt_music = 0, opt_sound = 4;     // the music is a draft and stays off for now
 volatile bool audio_quiet; char now_playing[24] = "";
static SndShared raw __attribute__((aligned(32))); static volatile SndShared *sh; static struct { float v, to, k; int pan; bool on; } ch[N_CH];
static uint16_t tim[128];                                                // timer for a sample made at note 60, by note
static uint32_t seed = 99; static int rn(int n) { seed = seed * 1664525u + 1013904223u; return (seed >> 16) % n; }
enum { CH_PAD = 0, CH_BASS = 3, CH_KICK, CH_SNARE, CH_HAT, CH_LEAD, CH_KEY, CH_KEY2, CH_ROLL, CH_GRIND, CH_FX };
static void vol(int c, float v) { int k = v <= 0 ? 0 : v >= 1 ? 127 : (int)(v * 127); sh->ch[c].cnt = (sh->ch[c].cnt & ~0x7Fu) | k; }
static void play(int c, int s, int note, float v, int pan) {
    const Snd *q = &snd[s]; int k = note - q->note + 60; if (k < 0) k = 0; if (k > 127) k = 127; volatile SndCh *o = &sh->ch[c];
    o->src = (uint32_t)snd_bin + q->off; o->len = q->len; o->timer = tim[k]; o->cnt = BIT(31) | 1 << 29 | (q->loop ? 1 : 2) << 27 | pan << 16; vol(c, v); o->gen++; ch[c].v = ch[c].to = v; ch[c].k = 1; ch[c].on = true;
}
static void off(int c) { sh->ch[c].cnt = 0; ch[c].on = false; ch[c].v = ch[c].to = 0; }
static void glide(int c, float to, float k) { ch[c].to = to; ch[c].k = k; }
static int brass(int n) { int b = S_BRASS; for (int i = 1; i < 4; i++) if (n > snd[S_BRASS + i].note - 4) b = S_BRASS + i; return b; }
// ---------------------------------------------------------------- the tunes
static const int8_t chords[6][4][5] = {                                  // bass, then four voices, from C
    {{0, 15, 19, 22, 26}, {8, 15, 19, 24, 27}, {5, 15, 20, 24, 27}, {7, 17, 21, 23, 27}},
    {{2, 17, 21, 24, 28}, {7, 17, 21, 23, 26}, {0, 16, 19, 23, 26}, {9, 16, 19, 24, 28}},
    {{0, 15, 19, 22, 26}, {3, 14, 19, 22, 26}, {10, 14, 17, 20, 24}, {5, 15, 20, 24, 27}},
    {{5, 15, 20, 24, 27}, {1, 15, 20, 24, 29}, {0, 15, 19, 22, 27}, {7, 17, 20, 23, 26}},
    {{9, 19, 23, 24, 28}, {5, 16, 21, 24, 28}, {2, 17, 21, 24, 28}, {4, 16, 20, 23, 26}},
    {{0, 14, 19, 22, 27}, {10, 14, 17, 22, 26}, {8, 15, 19, 24, 26}, {7, 14, 17, 23, 27}}};
static const char *const names[6] = {"Low water", "Wet stone", "Last tram", "Blue lamps", "Rust", "The long way"};
static int tune, key = -3, chord, step, wait, bar; static float feel; static bool was_loud, slammed_; static volatile uint32_t todo;
static int voice(int i) { return 48 + key + chords[tune][chord][i]; }
static void pads(float v) { for (int i = 0; i < 3; i++) { int n = voice(i + 1); play(CH_PAD + i, brass(n), n, 0, 34 + i * 30); glide(CH_PAD + i, v, .035f); } }
static int scale_note(int k) { int n = voice(1 + (k & 3)) + 12; if (k & 4) n += 12; return n; }
static void next_chord(void) { chord = (chord + 1) & 3; if (!chord && ++bar % 4 == 0) { tune = (tune + 1 + rn(4)) % 6; key = rn(7) - 5; strcpy(now_playing, names[tune]); } }
static void sixteenth(float g) {
    bool loud = sk.loud > 0; int m = sk.mode; float speed = m == M_ROLL ? sk.spd / 11 : m == M_WALK ? .12f : m == M_GRIND ? .9f : m == M_SWING || m == M_WALL ? 1 : feel; feel += (minf(1, speed) - feel) * .12f; bool air = m == M_AIR && sk.air_t > .25f;
    int s = step & 15;
    if (loud) {                                                           // the same chords, twice as awake
        if (s == 0) { next_chord(); pads(.13f * g); } static const uint8_t bl[16] = {1, 0, 0, 2, 0, 0, 1, 0, 1, 0, 3, 0, 2, 0, 1, 3}; if (bl[s]) play(CH_BASS, S_SLAP, voice(0) - 12 + (bl[s] == 2 ? 12 : bl[s] == 3 ? 10 : 0), .75f * g, 64);
        if ((s & 3) == 0) play(CH_KICK, S_KICK, 60, .9f * g, 64); if ((s & 7) == 4) play(CH_SNARE, S_SNARE, 60, .7f * g, 60); play(CH_HAT, S_HAT, 60, ((s & 3) == 2 ? .5f : .22f) * g, 78);
        static const uint16_t cl = 0x5492; if (cl >> s & 1) play(CH_KEY, S_CLAV, voice(1 + rn(3)) + 12, .4f * g, 44); if (s == 14 || (s == 6 && rn(2))) { play(CH_LEAD, S_LEAD, scale_note(rn(8)), .3f * g, 84); glide(CH_LEAD, 0, .06f); }
    } else if (!slammed_) {
        if (s == 0) { if ((step & 31) == 0) next_chord(); if ((step & 31) == 0) pads((air ? .16f : .25f) * g); }
        if (s == 0 || (s == 10 && feel > .3f) || (sk.man_on && (s & 3) == 0)) play(CH_BASS, S_BASS, voice(sk.man_on ? (s >> 2) & 3 : 0) - 12 - (sk.man_on && (s >> 2 & 3) ? 12 : 0), .7f * g, 60);
        if (!air && feel > .25f) { if (s == 0 || (s == 7 && feel > .6f) || s == 10) play(CH_KICK, S_KICK, 58, .55f * minf(1, feel + .2f) * g, 64); if (s == 4 || s == 12) play(CH_SNARE, feel > .75f ? S_SNARE : S_BRUSH, 60, .42f * minf(1, feel + .2f) * g, 58); }
        if ((s & 3) == 0 || (s & 3) == 3) if (feel > .12f || (s & 3) == 0) play(CH_HAT, (s & 7) == 0 ? S_RIDE : S_HAT, 60, (air ? .3f : .12f + .2f * feel) * g, 80);
        if (rn(16) < (air ? 5 : 2) && (s & 1) == 0) play(CH_KEY + (step >> 1 & 1), S_KEYS, scale_note(rn(8)), .3f * g, 30 + rn(70));
    }
    step++; wait = loud ? 8 : s & 1 ? 9 : 13;                             // swung when it is quiet, straight when it is Loud
}
void audio_event(uint32_t ev) { todo |= ev; }
void audio_tick(void) {
    if (!sh) return;
    uint32_t e = todo; todo = 0; float g = opt_music * .25f, x = opt_sound * .25f; static bool hush; if (audio_quiet != hush) { hush = audio_quiet; if (hush) for (int i = 0; i < N_CH; i++) if (i >= CH_ROLL) off(i); } if (hush) { g *= .5f; e = 0; }
    static int fx; int c = CH_FX + (fx++ & 3); int pan = 64;
#define FX(bit, s, n, v) if (e & (bit)) { play(c, s, n, (v) * x, pan); c = CH_FX + (fx++ & 3); }
    FX(EV_POP, S_POP, 60, 1) FX(EV_LAND, S_LAND, 60, .9f) FX(EV_CATCH, S_CLICK, 60, .7f) FX(EV_PUSH, S_STEP, 55, .6f) FX(EV_STEP, S_STEP, 60, .35f) FX(EV_SLAM, S_SLAM, 60, 1) FX(EV_WEB, S_WEB, 60, .8f) FX(EV_LETGO, S_WEB, 67, .4f) FX(EV_SPLASH, S_SPLASH, 60, 1) FX(EV_TAG, S_SPRAY, 60, .9f) FX(EV_VALVE, S_SPLASH, 48, 1)
    if (e & (EV_LINE | EV_NOD | EV_VALVE | EV_PILL)) { play(CH_KEY, S_KEYS, scale_note(4), .55f * g, 50); play(CH_KEY2, S_KEYS, scale_note(6), .5f * g, 78); }
    else if (e & EV_TRICK) play(CH_KEY, S_KEYS, scale_note(sk.tricks & 7), .5f * g, 64);
    if ((e & EV_LAND) && sk.in_line && sk.tricks > 1 && !slammed_ && sk.loud <= 0) { next_chord(); pads(.26f * g); step = (step + 15) & ~15; wait = 3; }
    if (e & EV_GRIND) play(CH_LEAD, S_LEAD, scale_note(1), .26f * g, 72);  // one held note for as long as he is on it
    if (sk.mode != M_GRIND && ch[CH_LEAD].on && sk.loud <= 0) glide(CH_LEAD, 0, .05f);
    if (e & EV_SLAM) { slammed_ = true; for (int i = 1; i < 3; i++) glide(CH_PAD + i, 0, .1f); play(CH_PAD, brass(45), 36 + key + chords[tune][chord][0], .3f * g, 64); play(CH_BASS, S_BASS, 24 + key + chords[tune][chord][0], .9f * g, 64); }
    if (slammed_ && sk.mode != M_SLAM) { slammed_ = false; step = 0; wait = 20; }
    if ((sk.loud > 0) != was_loud) { was_loud = sk.loud > 0; step = 0; wait = 6; }
    // wheels and metal
    bool roll = sk.mode == M_ROLL && sk.spd > .4f && !hush, grind = sk.mode == M_GRIND && !hush; static bool r_on, g_on;
    if (roll) { float v = minf(.55f, .08f + sk.spd * .035f) * x; int n = 48 + (int)minf(22, sk.spd * 1.3f); if (!r_on) play(CH_ROLL, S_ROLL, n, v, 64); sh->ch[CH_ROLL].timer = tim[n]; vol(CH_ROLL, v); } else if (r_on) off(CH_ROLL); r_on = roll;
    if (grind) { float v = minf(.4f, .12f + sk.spd * .02f) * x; int n = edges[sk.edge].kind == E_LEDGE ? 48 : 62; if (!g_on) play(CH_GRIND, S_GRIND, n, v, 64); vol(CH_GRIND, v); } else if (g_on) off(CH_GRIND); g_on = grind;
    for (int i = 0; i < CH_ROLL; i++) if (ch[i].on && ch[i].v != ch[i].to) { ch[i].v += (ch[i].to - ch[i].v) * ch[i].k; if (absf(ch[i].v - ch[i].to) < .004f) { ch[i].v = ch[i].to; if (ch[i].to <= 0) { off(i); continue; } } vol(i, ch[i].v); }
    if (opt_music && --wait <= 0) sixteenth(g);
}
void audio_init(void) {
    for (int n = 0; n < 128; n++) tim[n] = -(uint16_t)(16756991.f / (SND_RATE * powf(2, (n - 60) / 12.f)) + .5f);
    DC_FlushAll(); sh = (volatile SndShared *)memUncached(&raw); memset((void *)sh, 0, sizeof raw); strcpy(now_playing, names[0]); fifoSendValue32(FIFO_USER_01, (uint32_t)sh);
}
