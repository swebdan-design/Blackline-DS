// The lower screen: your deck from above, the timing of the trick, a map when you walk, and the menus. One bit, except when Loud.
#include <nds.h>
#include <stdio.h>
#include <string.h>
#include "audio.h"
#include "draw.h"
#include "sim.h"
#include "ui.h"
int ui_page = UI_TITLE; bool opt_goofy; static int cur[8]; static uint8_t buf[256 * 192] __attribute__((aligned(32))); static char note[40]; static float note_t; static bool lit;
void ui_init(void) {
    videoSetModeSub(MODE_5_2D); vramSetBankH(VRAM_H_SUB_BG); vramSetBankI(VRAM_I_SUB_BG_0x06208000); bgInitSub(3, BgType_Bmp8, BgSize_B8_256x256, 0, 0);
    static const uint16_t p[8] = {RGB15(3, 3, 3), RGB15(28, 27, 25), RGB15(6, 2, 15), RGB15(31, 31, 0), RGB15(31, 8, 18), RGB15(5, 31, 31), RGB15(31, 31, 31), RGB15(31, 18, 2)}; for (int i = 0; i < 8; i++) BG_PALETTE_SUB[i] = p[i];
}
void ui_say(const char *s) { strncpy(note, s, sizeof note - 1); note_t = 2.6f; }

// ---------------------------------------------------------------- the menus
static const char *const cheat_name[N_CHEAT] = {"Spider", "Moon", "Never fall", "Rocket", "Ice", "Giant", "Paper", "Big head", "Loud"};
static const char *const cheat_what[N_CHEAT] = {"HOLD R TO SWING. JUMP FROM ANY ROOF", "EVERYTHING FALLS SLOWLY", "BAD LANDINGS BOUNCE", "A IS A ROCKET, IN THE AIR AS WELL", "NOTHING GRIPS", "TWICE THE SIZE", "FLAT AS A STICKER", "THE HAT DOES NOT FIT", "FULL COLOUR, ALL NIGHT"};
static const char *const ride_what[N_RIDE] = {"THE REAL THING", "FAST, AND TURNS LIKE A SHIP", "SPINS BY ITSELF", "FLOATS ON THE CANAL", "HEAVY, BUT IT CAN JUMP"};
static const char *const menu_[] = {"Carry on", "Ride", "Lines", "Move it", "Options", "Go to marker"}, *const build_[] = {"Plank", "Barrier", "Cone", "Clear all"};
static int count(int p) { return p == UI_MENU ? 6 : p == UI_RIDE ? N_RIDE : p == UI_LINES ? N_LINE : p == UI_BUILD ? 4 : p == UI_OPTIONS ? 5 : p == UI_CHEATS ? N_CHEAT : 1; }
static bool locked(int c) { return c == C_LOUD && !sk.found_loud; }
static void build(int kind) {
    if (kind == P_NONE) { for (int i = 0; i < N_PROP; i++) prop_place(i, P_NONE, 0, -99, 0, 0); ui_say("CLEARED"); return; }
    static int at; int i = at; for (int k = 0; k < N_PROP; k++) if (props[(at + k) % N_PROP].kind == P_NONE) { i = (at + k) % N_PROP; break; } at = (i + 1) % N_PROP;
    float a = atan2f(sk.f.x, sk.f.z); a = floorf(a / (PI / 2) + .5f) * PI / 2; vec p = vadd(sk.p, V(sinf(a) * 7, 1, cosf(a) * 7)); world_near(p); Hit h = world_hit(p); if ((sk.mode != M_ROLL && sk.mode != M_WALK) || h.n.y < .97f || h.d > 1.6f || h.d < .4f) { ui_say("NEEDS FLAT GROUND AHEAD"); return; }
    prop_place(i, kind, p.x, p.y - h.d, p.z, kind == P_BARRIER ? a : a); ui_page = UI_PLAY; ui_say(kind == P_PLANK ? "PLANK DOWN" : kind == P_BARRIER ? "BARRIER DOWN" : "CONE DOWN");
}
static void leave(void) { ui_page = UI_PLAY; note_t = 0; save_now(); }
void ui_step(uint32_t dn) {
    if (note_t > 0) note_t -= 1 / 30.f;
    if (ui_page == UI_PLAY) { if (dn & B_START) { ui_page = UI_MENU; cur[UI_MENU] = 0; } return; }
    if (ui_page == UI_TITLE) { if (dn & (B_START | B_A)) ui_page = UI_PLAY; return; }
    int *c = &cur[ui_page], n = count(ui_page); if (dn & B_DOWN) *c = (*c + 1) % n; if (dn & B_UP) *c = (*c + n - 1) % n;
    if (dn & B_START) { leave(); return; }
    if (dn & B_B) { if (ui_page == UI_MENU) leave(); else ui_page = ui_page == UI_CHEATS ? UI_OPTIONS : UI_MENU; return; }
    int turn = dn & (B_A | B_RIGHT) ? 1 : dn & B_LEFT ? -1 : 0; if (!turn) return; bool a = dn & B_A;
    switch (ui_page) {
    case UI_MENU: if (!a) return; switch (*c) { case 0: leave(); break; case 1: ui_page = UI_RIDE; cur[UI_RIDE] = ride; break; case 2: ui_page = UI_LINES; break; case 3: ui_page = UI_BUILD; break; case 4: ui_page = UI_OPTIONS; cur[UI_OPTIONS] = 0; break; case 5: leave(); sk.ask = 0; sim_mark(); break; } break;
    case UI_RIDE: if (a) { ride = *c; if (sk.mode == M_GRIND) sk.bal = 0; leave(); } break;
    case UI_BUILD: if (a) build(*c); break;
    case UI_OPTIONS: if (*c == 0 && a) { ui_page = UI_CHEATS; } if (*c == 1) opt_catch = !opt_catch; if (*c == 2) { sk.goofy = opt_goofy = !opt_goofy; } if (*c == 3) opt_sound = a ? (opt_sound + 1) % 5 : (int)clampf(opt_sound + turn, 0, 4); if (*c == 4 && a) { ui_say(save_now() ? "SAVED" : "NO CARD TO SAVE TO"); } break;
    case UI_CHEATS: if (locked(*c)) { ui_say("TAKE THE PILL FIRST"); break; } cheat[*c] = !cheat[*c]; if (*c == C_LOUD && !cheat[C_LOUD]) loud_stop(); if (*c == C_SPIDER && cheat[C_SPIDER]) sk.p.y += .02f; break;
    }
}

// ---------------------------------------------------------------- pictures
#define FG (lit ? 6 : 1)
#define BGC (lit ? 2 : 0)
static void at_(float (*o)[2], const float (*p)[2], int n, float cx, float cy, float a, float s) { float c = cosf(a) * s, d = sinf(a) * s; for (int i = 0; i < n; i++) { o[i][0] = cx + p[i][0] * c - p[i][1] * d; o[i][1] = cy + p[i][0] * d + p[i][1] * c; } }
static void deck(float cx, float cy, float a, float roll) {
    enum { L = 92, W = 26, N = 9 }; float w = absf(cosf(roll)), p[N * 2][2], q[N * 2][2], h = maxf(3, W * w); bool under = cosf(roll) < 0; for (int s = 0; s < 2; s++) for (int i = 0; i < N; i++) { float b = -PI / 2 + i * PI / (N - 1), k = s ? -1 : 1; p[s * N + i][0] = k * (L - W + cosf(b) * W); p[s * N + i][1] = k * sinf(b) * h; }
    at_(q, p, N * 2, cx, cy, a, 1); d_poly(q, N * 2, lit ? under ? 7 : 5 : under ? CHECK : 0);
    d_loop(q, N * 2, FG, 2); float ca = cosf(a), sa = sinf(a);
#define PT(X, Y) (int)(cx + (X) * ca - (Y) * sa), (int)(cy + (X) * sa + (Y) * ca)
    if (!under) { { static int8_t gr[110][2]; if (!gr[0][0]) for (int i = 0; i < 110; i++) { gr[i][0] = (int8_t)((hashf(i, 1, 1) - .5f) * L * 1.7f) | 1; gr[i][1] = (int8_t)((hashf(i, 2, 1) - .5f) * 100); } int c = (int)(ca * 256), s = (int)(sa * 256), k = (int)(h * 1.6f * 2.56f); for (int i = 0; i < 110; i++) { int x = gr[i][0], y = gr[i][1] * k >> 8; d_dot((int)cx + ((x * c - y * s) >> 8), (int)cy + ((x * s + y * c) >> 8), FG); } } for (int z = -1; z <= 1; z += 2) for (int e = -5; e <= 5; e += 10) for (int f = -5; f <= 5; f += 10) d_circ(PT(z * 52 + f, e * w), 1, FG); }
    else for (int z = -52; z <= 52; z += 104) { d_line(PT(z, -h - 3), PT(z, h + 3), FG, 5); for (int e = -1; e <= 1; e += 2) { float u[4][2] = {{z - 9, e * (h - 2) - 5}, {z + 9, e * (h - 2) - 5}, {z + 9, e * (h - 2) + 5}, {z - 9, e * (h - 2) + 5}}, o[4][2]; at_(o, u, 4, cx, cy, a, 1); d_poly(o, 4, FG); } }
}
static void shoe(float cx, float cy, float a) {
    static const float P[13][2] = {{-7, -19}, {-9, -12}, {-8, -2}, {-9, 8}, {-8, 16}, {-3, 21}, {3, 21}, {8, 16}, {9, 8}, {7, -2}, {8, -12}, {6, -19}, {0, -22}}; float q[13][2], p[13][2]; at_(q, P, 13, cx, cy, a, 1.32f); d_poly(q, 13, BGC); at_(q, P, 13, cx, cy, a, 1.12f); d_poly(q, 13, FG); for (int i = 0; i < 13; i++) { p[i][0] = P[i][0] * .62f; p[i][1] = P[i][1] * .5f - 6; } at_(q, p, 13, cx, cy, a, 1.12f); d_poly(q, 13, lit ? 4 : 0);
}
static void head(const char *s) { int h = 22, g = 6; while (d_deco_w(s, h, g) > 236 && h > 10) { h -= 2; if (g > 3) g--; } d_deco(s, 128, 12, h, 2, lit ? 3 : 1, g); }
static void beat(float u, const char *s, bool on, int y) { int x = 24 + (int)(u * 208); d_dia(x, y, 6, BGC); d_dia(x, y, 5, FG); if (!on) d_dia(x, y, 3, BGC); d_mid(s, x, y + 10, FG); }
static void riding(float t) {
    static float fl, fr, a1, a2; int m = sk.mode; bool fk = sk.fakie != sk.goofy; float a = m == M_GRIND ? clampf(sk.gyaw, -.34f, .34f) : sk.lean * -.05f, by = 97; const char *title = sk.last_t > 0 ? sk.last : m == M_SLAM ? "Slam" : sk.man_on ? sk.man_on > 0 ? "Manual" : "Nose manual" : m == M_WALL ? "Wall ride" : "";
    if (sk.shoves) a += sk.shove * sk.sdir * (fk ? -1 : 1); float roll = sk.roll; if (m == M_GRIND) { if (!lit) d_tone(0, 80, 256, 32, 4); d_rect(0, 78, 256, 2, FG); d_rect(0, 113, 256, 2, FG); }
    bool flying = sk.kicks || sk.shoves; float w1 = 0, w2 = 0; a1 = .12f; a2 = -.08f; if (m == M_ROLL && sk.push_t > 0) { w1 = -44 * sinf(clampf(sk.push_t, 0, 1) * PI); } if (flying) { w1 = 26; w2 = sk.kicks < 0 ? 24 : -24; a2 = sk.kicks > 0 ? -.6f : .6f; } fl += (w1 - fl) * .35f; fr += (w2 - fr) * .35f;
    deck(128, by, a + (m == M_SLAM ? sk.slam_t * 3 : 0), roll); int bx = fk ? 184 : 72, fx = fk ? 72 : 184; if (m == M_SLAM) { shoe(40, 70, 1.9f); shoe(220, 130, -.7f); for (int i = 0; i < 50; i++) { float b = hashf(i, 1, 7) * 6.28f, r = 30 + hashf(i, 2, 7) * 90; d_rect(128 + (int)(cosf(b) * r), 96 + (int)(sinf(b) * r * .4f), 1 + (i & 1), 1, FG); } }
    else if (ride == R_BOARD) { float C = m == M_GRIND ? cosf(a) : 1, S = m == M_GRIND ? sinf(a) : 0; shoe(128 + (bx - 128) * C, by + 3 - fl + (bx - 128) * S, a1 + (S ? a : 0)); shoe(128 + (fx - 128) * C, by - 2 + fr + (fx - 128) * S, a2 + (S ? a : 0)); if (sk.grab) for (int k = 0; k < 4; k++) { int x = 112 + k * 8; d_rect(x - 1, 101 - (k == 1 || k == 2 ? 4 : 0), 8, 40, BGC); d_rect(x, 102 - (k == 1 || k == 2 ? 4 : 0), 6, 40, FG); } }
    else d_mid(ride_name[ride], 128, by - 3, FG);
    if (*title) head(title);
    int y = 158; char b[40];
    if (sk.ask == 1) { d_rect(20, 120, 216, 60, BGC); d_frame(20, 120, 216, 60, FG); d_deco("Take it", 128, 128, 18, 2, FG, 5); d_mid("B  YES        X  NO", 128, 160, FG); }
    else if (m == M_GRIND || sk.man_on) { float q = m == M_GRIND ? sk.bal : sk.man; d_line(48, y, 208, y, FG, 1); for (int x = 48; x <= 208; x += 40) d_line(x, y - (x == 128 ? 7 : 3), x, y + (x == 128 ? 7 : 3), FG, 1); d_dia(128 + (int)(clampf(q, -1, 1) * 78), y, 7, lit ? 3 : 1); d_mid(m == M_GRIND ? "LEFT / RIGHT HOLDS THE BALANCE" : "UP / DOWN HOLDS THE BALANCE", 128, y + 15, FG); }
    else if (m == M_WALL && sk.tag_n > 0) { static const float A[3][2] = {{0, -11}, {11, 9}, {-11, 9}}; for (int i = 0; i < sk.tag_n; i++) { float q[3][2]; at_(q, A, 3, 76 + i * 34, 160, (sk.tag_seq >> (i * 2) & 3) * PI / 2, i ? .8f : 1.3f); d_poly(q, 3, i ? 6 : 3); } }
    else if (sk.load > 0 || (m == M_AIR && (flying || sk.air_t < 1.2f))) { bool air = m == M_AIR; d_line(24, y, 232, y, FG, 1); beat(0, "LOAD", sk.load > 0 || air, y); beat(.3f, "POP", air, y); beat(.5f, "FLICK", flying, y); beat(.86f, "CATCH", air && !flying && sk.air_t > .3f && sk.last_t > 0, y); if (air) { float turn = maxf(absf(sk.roll), absf(sk.shove)) / (2 * PI); d_rect(24 + 104, y - 1, (int)(clampf(turn, 0, 1) * 75), 3, lit ? 3 : 1); } }
    else { if (sk.in_line && sk.tricks) { snprintf(b, sizeof b, "LINE  %d", sk.tricks); d_mid(b, 128, 148, FG); } d_mid(m == M_SLAM ? "SELECT  TRY AGAIN" : sk.spd < 1 && m == M_ROLL ? "UP TO GO    B OLLIE    Y GET OFF" : m == M_AIR && sk.vert ? "Y FLIP   A GRAB   X GRIND   L R SPIN" : "", 128, 164, FG); }
    if (lit) { d_rect(20, 184, 216, 4, 1); d_rect(20, 184, (int)(216 * sk.loud / 90), 4, 3); for (int i = 0; i < 5; i++) d_dia(14 + i * 57, 60 + (int)(sinf(t * 6 + i * 1.7f) * 9), 3 + (i & 1) * 2, 3 + i % 3); }
}
#define MX(z) (int)(((z) + 30) * .382f)
#define MY(x) (int)(96 - (x) * .36f)
static void map_base(void) {
    for (int i = 0; i < n_tower; i++) { const Tower *w = &towers[i]; int x = MX(w->z - w->hz), y = MY(w->x + w->hx); d_frame(x, y, MX(w->z + w->hz) - x, MY(w->x - w->hx) - y, FG); }
    for (int x = 0; x < 256; x++) { float z = x / .382f - 30, c = cut_x(z); int a = MY(c + 16), b = MY(c - 16); if (!lit) { bool wet = flooded(z); for (int y = a; y <= b; y++) d_dot(x, y, wet ? (x + y) & 1 : ((x & 1) + (y & 1) * 2) == 0); } d_dot(x, a, FG); d_dot(x, b, FG); }
    const Rect *r[2] = {&SQUARE, &TANKS}; for (int i = 0; i < 2; i++) { int x = MX(r[i]->z0), y = MY(r[i]->x1), w = MX(r[i]->z1) - x, h = MY(r[i]->x0) - y; d_rect(x, y, w, h, BGC); d_frame(x, y, w, h, FG); d_mid(i ? "TANKS" : "SQUARE", x + w / 2, y + h / 2 - 3, FG); }
    for (int i = 0; i < N_VALVE; i++) if (!valve_open[i]) { int x = MX(valve_at[i].z), y = MY(valve_at[i].x); d_circ(x, y, 4, BGC); d_circ(x, y, 3, FG); d_circ(x, y, 1, BGC); }
}
static void map(void) {                                                   // the streets are drawn once and kept
    static uint8_t base[256 * 192]; static int made = -1; int k = 1 + lit * 8 + (valve_open[0] | valve_open[1] << 1 | valve_open[2] << 2) * 16; if (k != made) { made = k; map_base(); memcpy(base, buf, sizeof buf); } else memcpy(buf, base, sizeof buf);
    if (sk.has_mark) { int x = MX(sk.mark.z), y = MY(sk.mark.x); d_line(x, y, x, y - 8, FG, 1); d_rect(x, y - 8, 6, 4, FG); }
    if (guard.state >= 0) { int x = MX(guard.p.z), y = MY(guard.p.x); d_rect(x - 2, y - 2, 5, 5, BGC); d_rect(x - 1, y - 1, 3, 3, FG); }
    static const float A[4][2] = {{0, -8}, {6, 7}, {0, 4}, {-6, 7}}; float q[4][2], a = atan2f(sk.f.x, sk.f.z); a = PI / 2 - a; at_(q, A, 4, MX(sk.p.z), MY(sk.p.x), a, 1.6f); d_poly(q, 4, BGC); at_(q, A, 4, MX(sk.p.z), MY(sk.p.x), a, 1); d_poly(q, 4, lit ? 3 : 1);
    d_rect(0, 0, 256, 13, BGC); d_rect(0, 179, 256, 13, BGC);
    d_mid(sk.p.z < PIPE_END + 10 && absf(sk.p.x) < 20 ? "THE PIPE" : sk.p.x > SQUARE.x0 && sk.p.z > SQUARE.z0 && sk.p.z < SQUARE.z1 ? "THE SQUARE" : sk.p.x < TANKS.x1 && sk.p.z > TANKS.z0 && sk.p.z < TANKS.z1 ? "THE TANKS" : absf(sk.p.x - cut_x(sk.p.z)) < 16 && sk.p.y < -1 ? "THE CUT" : "THE STREET", 128, 3, FG);
    if (sk.valve) { d_rect(30, 74, 196, 44, BGC); d_frame(30, 74, 196, 44, FG); d_mid("TAP L AND R TO TURN THE VALVE", 128, 82, FG); d_frame(48, 98, 160, 10, FG); d_rect(50, 100, (int)(156 * sk.valve_u), 6, FG); }
    d_mid(sk.mode == M_SWING ? "LET GO OF R ON THE WAY UP" : cheat[C_SPIDER] ? "HOLD R TO SWING   Y BOARD   B JUMP" : "A RUN   B JUMP   Y BOARD   L R LOOK", 128, 182, FG);
}
static void row(int i, int n, const char *s, const char *v, bool on) { int step = 23, y = 38 + i * step; if (on) d_rect(14, y - 4, 228, step - 2, FG); int c = on ? BGC : FG; if (n > 6) d_text(s, 24, y + 1, c, 1); else d_text(s, 24, y - 1, c, 2); if (v) d_text(v, 234 - d_width(v), n > 6 ? y + 1 : y + 3, c, 1); }
static void foot(const char *s) { d_mid(note_t > 0 ? note : s, 128, 181, FG); }
static void menus(void) {
    int c = cur[ui_page], n = count(ui_page); char b[24]; static const char *const T[] = {"", "", "Blackline", "Ride", "Lines", "Move it", "Options", "Cheats"}; d_deco(T[ui_page], 128, 9, 20, 2, FG, 6); static const char *const vol_[5] = {"OFF", "1", "2", "3", "4"};
    if (ui_page == UI_MENU) { for (int i = 0; i < n; i++) row(i, 6, menu_[i], i == 1 ? ride_name[ride] : 0, i == c); foot("A PICK    B BACK TO SKATING"); }
    if (ui_page == UI_RIDE) { for (int i = 0; i < n; i++) row(i, 6, ride_name[i], i == ride ? "*" : 0, i == c); foot(ride_what[c]); }
    if (ui_page == UI_BUILD) { for (int i = 0; i < n; i++) row(i, 6, build_[i], 0, i == c); foot("GOES DOWN IN FRONT OF YOU. FOUR AT MOST"); }
    if (ui_page == UI_OPTIONS) { static const char *const O[] = {"Cheats", "Catch flips", "Stance", "Sound", "Save now"}; const char *v[5] = {">", opt_catch ? "BY ITSELF" : "BY HAND", opt_goofy ? "GOOFY" : "REGULAR", vol_[opt_sound], 0}; for (int i = 0; i < n; i++) row(i, 6, O[i], v[i], i == c); static const char *const F[] = {"THE FUN DRAWER", "BY HAND: PRESS B OR DOWN TO CATCH", "WHICH FOOT IS IN FRONT", "", "IT ALSO SAVES WHEN YOU LEAVE THE MENU"}; foot(F[c]); }
    if (ui_page == UI_CHEATS) { int step = 15; for (int i = 0; i < n; i++) { int y = 37 + i * step; if (i == c) d_rect(14, y - 4, 228, step, FG); int k = i == c ? BGC : FG; bool lk = locked(i); d_text(lk ? "?????" : cheat_name[i], 24, y, k, 1); d_text(cheat[i] ? "ON" : "-", 234 - d_width(cheat[i] ? "ON" : "-"), y, k, 1); } foot(locked(c) ? "SOMEONE LEFT IT IN THE STREET" : cheat_what[c]); }
    if (ui_page == UI_LINES) for (int i = 0; i < N_LINE; i++) { const Line *l = &lines[i]; int y = 40 + i * 35; if (i == c) d_rect(8, y - 3, 3, 28, FG); if (!l->n) { d_text("EMPTY", 18, y, FG, 1); for (int x = 18; x < 238; x += 6) d_dot(x, y + 18, FG); continue; }
        snprintf(b, sizeof b, "%d", l->tricks); d_text(b, 238 - d_width(b), y, FG, 1); char s[37]; strncpy(s, l->name, 36); s[36] = 0; while (d_width(s) > 196) s[strlen(s) - 1] = 0; d_text(s, 18, y, FG, 1); int lo = 32767, hi = -32768; for (int k = 0; k < l->n; k++) { if (l->p[k][1] < lo) lo = l->p[k][1]; if (l->p[k][1] > hi) hi = l->p[k][1]; } if (hi - lo < 64) hi = lo + 64;
        for (int k = 1; k < l->n; k++) d_line(18 + (k - 1) * 220 / (l->n - 1), y + 24 - (l->p[k - 1][1] - lo) * 13 / (hi - lo), 18 + k * 220 / (l->n - 1), y + 24 - (l->p[k][1] - lo) * 13 / (hi - lo), FG, 2); }
    if (ui_page == UI_LINES) foot("YOUR BEST FOUR. WHEN LOUD, THEY ARE RAILS");
}
static void title(float t) {
    d_frame(4, 4, 248, 184, 1); deck(128, 58, sinf(t * .5f) * .08f, 0); if ((int)(t * 1.5f) & 1) d_mid("PRESS A", 128, 98, 1);
    static const char *const L[][2] = {{"UP", "GO.  DOWN STOPS"}, {"B", "HOLD, LET GO TO OLLIE"}, {"Y", "FLIP + ANY DIRECTION"}, {"A", "GRAB + ANY DIRECTION"}, {"X", "GRIND"}, {"L R", "SPIN. BOTH: OFF THE BOARD"}}; for (int i = 0; i < 6; i++) { d_text(L[i][0], 62 - d_width(L[i][0]), 113 + i * 12, 1, 1); d_text(L[i][1], 70, 113 + i * 12, 1, 1); }
}
static void draw(float t) {
    pad = (Pad){buf, 256, 192}; lit = sk.loud > 0; d_clear(BGC);
    if (ui_page == UI_TITLE) title(t); else if (ui_page != UI_PLAY) menus(); else { if ((sk.mode == M_WALK || sk.mode == M_SWING) && sk.ask != 1) map(); else riding(t); if (note_t > 0 && sk.ask != 1) { int w = d_width(note) + 16; d_rect(128 - w / 2, 130, w, 15, FG); d_mid(note, 128, 134, BGC); } }
    DC_FlushRange(buf, sizeof buf); dmaCopyWords(3, buf, BG_GFX_SUB, sizeof buf);
}
// The lower screen is drawn a piece at a time, in whatever is left of each refresh, so it never holds the skating up
static uint32_t until; static bool inside_; static float now_; int ui_done;
void d_breath(void) { if (inside_ && (int32_t)(cpuGetTiming() - until) > 0) { inside_ = false; cothread_yield(); inside_ = true; } }
static int life(void *a) { (void)a; for (;;) { inside_ = true; draw(now_); inside_ = false; ui_done++; cothread_yield(); } return 0; }
void ui_draw(float t, uint32_t end) { static bool made; if (!made) { made = true; cothread_create(life, 0, 12 * 1024, COTHREAD_DETACHED); } now_ = t; until = end; cothread_yield(); }
