// Shared between render.c and skater.c: matrices, models and loose quads.
#pragma once
#include <nds.h>
#include "mesh.h"
#include "render.h"
typedef struct { uint32_t *ink, *loud; } Model;
void model_begin(void); Model model_end(void); Model model_raw(void);                           // everything m_* makes in between, at 8 times size
extern bool colour;                                                     // painting with Loud's palette this frame
void at_world(vec origin);                                              // loose quads near this point
void at_basis(vec p, vec r, vec n, vec f, float s);                      // a model placed by its own axes
void draw_model(Model m);
void pen(int ink, uint16_t loud, int id, int flags);                     // colour for loose quads. flags: 1 no haze, 2 see both sides. Above 255: how solid, 1-31
void pen_tex(int tex, int ink, uint16_t loud, int id);
void quad(vec a, vec b, vec c, vec d);
void quad_uv(vec a, vec b, vec c, vec d, int u0, int v0, int u1, int v1);
void strip(vec a, vec b, float w);                                      // a line that always faces the camera
void bill(vec p, float w, float h, int u0, int u1, int v1);              // a flat figure standing at p, facing the camera
bool seen(vec p, float r, float *dist);
enum { TX_FOLK = TX_N, TX_BROLLY = TX_FOLK + 5, TX_CART, TX_MAN, TX_TAG, TX_ALL };
void man_picture(int at);                                                // which of Nightjar's pictures of him to show, by where it lies
extern vec eye_r, eye_u, eye_f;
