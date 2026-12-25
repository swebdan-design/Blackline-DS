// Flat quads. Each carries a tone for the ink picture and a colour for Loud.
#pragma once
#include "world.h"
#include "models.h"
typedef struct { uint8_t ink, id, tex; uint16_t loud; } Mat;       // ink 0-31, loud BGR555. id 0-31 dark things, 32-63 pale things: that picks the outline
static inline Mat mat(int ink, int loud, int id) { return (Mat){ink, id, 0, loud}; }
#define M_EDGE mat(31, 0x43FF, 46)
enum { TX_NONE, TX_WALL0, TX_WALL1, TX_WALL2, TX_SHOP, TX_SIGN, TX_CAR, TX_N = TX_CAR + 6 };
void m_sink(QuadSink s);
void m_quad(vec a, vec b, vec c, vec d, vec out, Mat m);            // out: roughly which way it faces
void m_box(float x, float z, float hx, float hz, float y0, float y1, Mat side, Mat top);
void m_post(float x, float z, float r, float y0, float y1, Mat m);
void m_bar(vec a, vec b, float r, Mat m);
void m_tower(float x, float z, float hx, float hz, float h, int style, uint16_t col, int id, int row, int face);
void m_car_at(float x, float z, int kind, int dir);                      // one of Nightjar's: 0 taxi, 1 saloon, 2 van
void m_model(const MQuad *q, int n, vec at, float k, const Mat *main);     // one made in Blender. main: for its unpainted parts
