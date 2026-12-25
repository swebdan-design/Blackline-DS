// Plain 2D drawing into a buffer of one byte a dot. Used for the lower screen and to paint the textures.
#pragma once
#include <stdbool.h>
#include <stdint.h>
typedef struct { uint8_t *b; int w, h; } Pad;
#define CHECK 254                                                       // for d_poly: every other dot
extern Pad pad;                                                         // where everything below draws
void d_clear(int c); void d_dot(int x, int y, int c); void d_rect(int x, int y, int w, int h, int c); void d_tone(int x, int y, int w, int h, int tone);   // tone 0-16, dots of 1 on 0
void d_line(int x0, int y0, int x1, int y1, int c, int w); void d_frame(int x, int y, int w, int h, int c); void d_poly(const float (*p)[2], int n, int c); void d_loop(const float (*p)[2], int n, int c, int w); void d_circ(int x, int y, int r, int c); void d_dia(int x, int y, int r, int c);
int d_width(const char *s); void d_text(const char *s, int x, int y, int c, int k); void d_mid(const char *s, int cx, int y, int c);
int d_deco_w(const char *s, int h, int gap); void d_deco(const char *s, int cx, int y, int h, int w, int c, int gap);      // centred titles

void d_breath(void);                                                    // long jobs stop for breath between shapes
