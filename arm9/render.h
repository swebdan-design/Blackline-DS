#pragma once
#include "sim.h"
void render_init(void);
void scene(float t);                    // send one picture to the 3D chip
void picture_tick(void);                 // every refresh, from the interrupt
bool picture_waiting(void); void title_card(bool on);
extern bool full_colour;                // Loud, with the change over and done: shown straight from the 3D chip
extern int st_polys, st_verts; extern int far_view;
// skater.c
void skater_models(void); void skater_draw(float t); void things_draw(float t);
