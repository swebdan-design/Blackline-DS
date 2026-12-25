// Lines, tags, valves, cheats and choices, in one small file on the card. Written beside the old one first, then swapped in.
#include <fat.h>
#include <stdio.h>
#include <string.h>
#include "audio.h"
#include "sim.h"
#include "ui.h"
typedef struct { uint32_t magic; Line lines[N_LINE]; Tag tags[N_TAG]; uint8_t valve[N_VALVE], cheat[N_CHEAT], ride, catch_, goofy, sound, loud; uint8_t wear[MAX_EDGE]; uint32_t sum; } Save;
#define MAGIC 0x324C4B42
#define OLDER 0x314C4B42                                                // before flips caught themselves: same shape, one setting to leave alone
static bool card; static Save s; static const char file_[] = "/blackline.sav", tmp_[] = "/blackline.new";
static uint32_t sum(void) { uint32_t h = 2166136261u; const uint8_t *p = (const uint8_t *)&s; for (size_t i = 0; i < offsetof(Save, sum); i++) h = (h ^ p[i]) * 16777619u; return h; }
void save_init(void) {
    card = fatInitDefault(); if (!card) return; bool ok = false;
    for (int t = 0; t < 2 && !ok; t++) { FILE *f = fopen(t ? tmp_ : file_, "rb"); if (!f) continue; ok = fread(&s, 1, sizeof s, f) == sizeof s && (s.magic == MAGIC || s.magic == OLDER) && s.sum == sum(); fclose(f); }
    if (!ok) return;
    memcpy(lines, s.lines, sizeof lines); memcpy(tags, s.tags, sizeof tags); memcpy(valve_open, s.valve, sizeof valve_open); for (int i = 0; i < N_CHEAT; i++) cheat[i] = s.cheat[i]; ride = s.ride < N_RIDE ? s.ride : 0; if (s.magic == MAGIC) opt_catch = s.catch_; sk.goofy = opt_goofy = s.goofy; opt_sound = s.sound > 4 ? 4 : s.sound; sk.found_loud = s.loud; for (int i = 0; i < n_edge_fixed; i++) edges[i].wear = s.wear[i];
}
bool save_now(void) {
    if (!card) return false;
    memset(&s, 0, sizeof s); s.magic = MAGIC; memcpy(s.lines, lines, sizeof lines); memcpy(s.tags, tags, sizeof tags); memcpy(s.valve, valve_open, sizeof valve_open); for (int i = 0; i < N_CHEAT; i++) s.cheat[i] = cheat[i]; s.ride = ride; s.catch_ = opt_catch; s.goofy = opt_goofy; s.sound = opt_sound; s.loud = sk.found_loud; for (int i = 0; i < n_edge_fixed; i++) s.wear[i] = edges[i].wear; s.sum = sum();
    FILE *f = fopen(tmp_, "wb"); if (!f) return false; bool ok = fwrite(&s, 1, sizeof s, f) == sizeof s; if (fclose(f)) ok = false; if (!ok) return false; remove(file_); return rename(tmp_, file_) == 0;
}
