#include "draw.h"
#include "font.h"
#include <math.h>
#include <string.h>
Pad pad;
static const uint8_t bayer[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
void d_clear(int c) { memset(pad.b, c, pad.w * pad.h); }
void d_dot(int x, int y, int c) { if ((unsigned)x < (unsigned)pad.w && (unsigned)y < (unsigned)pad.h) pad.b[y * pad.w + x] = c; }
void d_rect(int x, int y, int w, int h, int c) { if (x < 0) { w += x; x = 0; } if (y < 0) { h += y; y = 0; } if (x + w > pad.w) w = pad.w - x; if (y + h > pad.h) h = pad.h - y; if (w <= 0) return; for (; h-- > 0; y++) memset(pad.b + y * pad.w + x, c, w); }
void d_tone(int x, int y, int w, int h, int tone) { for (int j = y; j < y + h; j++, d_breath()) for (int i = x; i < x + w; i++) d_dot(i, j, bayer[(j & 3) * 4 + (i & 3)] < tone); }
void d_line(int x0, int y0, int x1, int y1, int c, int w) { d_breath();
    int dx = x1 - x0, dy = y1 - y0, n = dx < 0 ? -dx : dx, m = dy < 0 ? -dy : dy; if (m > n) n = m; if (!n) n = 1; int X = (x0 << 16) + 0x8000, Y = (y0 << 16) + 0x8000, a = (dx * 65536) / n, b = (dy * 65536) / n, o = w >> 1;
    for (int i = 0; i <= n; i++, X += a, Y += b) { if (w == 1) d_dot(X >> 16, Y >> 16, c); else d_rect((X >> 16) - o, (Y >> 16) - o, w, w, c); }
}
void d_frame(int x, int y, int w, int h, int c) { d_rect(x, y, w, 1, c); d_rect(x, y + h - 1, w, 1, c); d_rect(x, y, 1, h, c); d_rect(x + w - 1, y, 1, h, c); }
void d_poly(const float (*p)[2], int n, int c) { d_breath();
    int q[40][2], lo = 1 << 20, hi = -(1 << 20); if (n > 40) n = 40; for (int i = 0; i < n; i++) { q[i][0] = (int)(p[i][0] * 256); q[i][1] = (int)(p[i][1] * 256); if (q[i][1] < lo) lo = q[i][1]; if (q[i][1] > hi) hi = q[i][1]; }
    lo >>= 8; hi >>= 8; if (lo < 0) lo = 0; if (hi >= pad.h) hi = pad.h - 1;
    for (int y = lo; y <= hi; y++) { int Y = y * 256 + 128, xs[12], m = 0; for (int i = 0; i < n && m < 12; i++) { const int *a = q[i], *b = q[i + 1 == n ? 0 : i + 1]; if ((a[1] <= Y) != (b[1] <= Y)) { int X = a[0] + (Y - a[1]) * (b[0] - a[0]) / (b[1] - a[1]), k = m++; while (k && xs[k - 1] > X) { xs[k] = xs[k - 1]; k--; } xs[k] = X; } } for (int i = 0; i + 1 < m; i += 2) { int a = (xs[i] + 128) >> 8, b = (xs[i + 1] + 128) >> 8; if (c != CHECK) d_rect(a, y, b - a, 1, c); else { if (a < 0) a = 0; if (b > pad.w) b = pad.w; for (int x = a; x < b; x++) pad.b[y * pad.w + x] = (x + y) & 1; } } }
}
void d_loop(const float (*p)[2], int n, int c, int w) { for (int i = 0; i < n; i++) { int j = i + 1 == n ? 0 : i + 1; d_line((int)(p[i][0] + .5f), (int)(p[i][1] + .5f), (int)(p[j][0] + .5f), (int)(p[j][1] + .5f), c, w); } }
void d_circ(int x, int y, int r, int c) { d_breath(); for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++) if (i * i + j * j <= r * r + r * 3 / 5) d_dot(x + i, y + j, c); }
void d_dia(int x, int y, int r, int c) { for (int j = -r; j <= r; j++) { int w = r - (j < 0 ? -j : j); d_rect(x - w, y + j, w * 2 + 1, 1, c); } }
static int up(int c) { return c >= 'a' && c <= 'z' ? c - 32 : c; }
int d_width(const char *s) { int w = 0; for (; *s; s++) w += *s == ' ' ? 4 : 6; return w ? w - 1 : 0; }
void d_text(const char *s, int x, int y, int c, int k) { for (; *s; s++) { d_breath(); int g = up(*s); if (g >= 32 && g < 97) for (int i = 0; i < 5; i++) for (int j = 0; j < 7; j++) if (glyph_[g - 32][i] >> j & 1) { if (k == 1) d_dot(x + i, y + j, c); else d_rect(x + i * k, y + j * k, k, k, c); } x += (*s == ' ' ? 4 : 6) * k; } }
void d_mid(const char *s, int cx, int y, int c) { d_text(s, cx - d_width(s) / 2, y, c, 1); }
int d_deco_w(const char *s, int h, int gap) { int x = 0, lw = h * 46 / 100; for (; *s; s++) { int c = up(*s); x += c < 'A' || c > 'Z' ? lw * 3 / 4 : (c == 'I' ? 0 : lw) + gap; } return x - gap; }
void d_deco(const char *s, int cx, int y, int h, int w, int c, int gap) {
    int lw = h * 46 / 100, x = cx - d_deco_w(s, h, gap) / 2;
    for (; *s; s++) { int g = up(*s); if (g >= '0' && g <= '9') { d_text((char[]){(char)g, 0}, x, y + h / 2 - 7, c, 2); x += 10 + gap; continue; } if (g < 'A' || g > 'Z') { x += lw * 3 / 4; continue; } bool I = g == 'I'; for (int i = stroke_at[g - 'A']; i < stroke_at[g - 'A' + 1]; i++) { const uint8_t *q = stroke_[i]; d_line(x + (I ? 0 : q[0] * lw / 100), y + q[1] * h / 100, x + (I ? 0 : q[2] * lw / 100), y + q[3] * h / 100, c, w); } x += (I ? 0 : lw) + gap; }
}
