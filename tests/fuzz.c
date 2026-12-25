// Looks for places to get stuck and for a camera that ends up somewhere silly: every edge, every bridge, and random play all over the map.
#include "../arm9/sim.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint32_t prev, r = 1; static uint32_t rn(void) { r = r * 1664525u + 1013904223u; return r >> 8; } static float rf(void) { return (rn() & 0xFFFF) / 65536.f; }
enum { STUCK, FLICKER, HANG, CAMIN, BLOCKED, JUMP, CAMJUMP, INSIDE, LONGAIR, N_BAD }; static const char *const NAME[] = {"stuck", "flicker", "hanging", "camera inside", "view blocked", "jumped", "camera jumped", "inside", "long air"};
static int bad[N_BAD]; static int shown[N_BAD], most = 3; static const char *what; static int run_id; static bool hitk[N_BAD];
static void tell(int k, const char *more) { if (hitk[k]) return; hitk[k] = true; bad[k]++; if (shown[k]++ < most) printf("%-14s %s #%d mode %d p %.2f %.2f %.2f v %.1f %.1f %.1f spd %.2f n %.2f %.2f %.2f edge %d et %.3f cam %.1f %.1f %.1f %s\n", NAME[k], what, run_id, sk.mode, sk.p.x, sk.p.y, sk.p.z, sk.v.x, sk.v.y, sk.v.z, sk.spd, sk.n.x, sk.n.y, sk.n.z, sk.edge, sk.et, cam.p.x, cam.p.y, cam.p.z, more); }
static vec old[90]; static int om[60], nstep, camin, block_, air_, hang; static bool settled;
static void begin(const char *w, vec p, vec f, float spd, int mode) { what = w; run_id++; sim_init(); pill_on = false; loud_stop(); prev = 0; memset(hitk, 0, sizeof hitk); nstep = camin = block_ = air_ = hang = 0; sk.p = p; sk.f = vnorm(V(f.x, 0, f.z)); sk.spd = spd; sk.mode = mode; sk.v = vmul(sk.f, spd); sk.ground = mode == M_WALK; sk.face = atan2f(f.x, f.z); cam.yaw = sk.face; cam.p = vmad(sk.p, sk.f, -5); cam.p.y += 2.4f; world_dirty(); world_near(p); }
static void go(int n, uint32_t held) { while (n--) {
    vec o = sk.p, c = cam.p; int m0 = sk.mode; sk.ev = 0; sim_step(held, held & ~prev); cam_step(); prev = held; world_near(sk.p); vec dp = vsub(sk.p, o), dc = vsub(cam.p, c); char s[80] = ""; bool moved = vlen(dp) > 3;
    if (moved && !(sk.ev & (EV_SPLASH | EV_OUT)) && !(held & B_SELECT) && m0 != M_SLAM) { snprintf(s, 80, "from %.1f %.1f %.1f mode %d", o.x, o.y, o.z, m0); tell(JUMP, s); }
    if (moved) { nstep = -30; camin = block_ = 0; } old[(nstep + 900) % 90] = sk.p; om[(nstep + 600) % 60] = m0 != sk.mode; nstep++; if (nstep < 0) continue;
    if (nstep > 90) { float far = 0; for (int i = 0; i < 90; i++) far = maxf(far, vlen(vsub(sk.p, old[i]))); static int still; still = far < .5f && (sk.mode == M_AIR || sk.mode == M_GRIND || sk.mode == M_SWING || sk.mode == M_WALL) ? still + 1 : 0; if (still > 30) tell(STUCK, ""); int k = 0; for (int i = 0; i < 60; i++) k += om[i]; if (k > 9) tell(FLICKER, ""); }
    Hit h = world_hit(sk.p); static int in; in = h.d < -.6f && sk.mode != M_SLAM ? in + 1 : 0; if (in > 6) tell(INSIDE, ""); hang = sk.mode == M_ROLL && sk.spd < .5f && (h.d > .4f || sk.n.y < .6f) ? hang + 1 : 0; if (hang > 60) tell(HANG, "");
    air_ = sk.mode == M_AIR ? air_ + 1 : 0; if (air_ > 420 && !cheat[C_SPIDER] && !cheat[C_ROCKET] && !cheat[C_MOON]) tell(LONGAIR, "");
    if (sk.mode == M_SLAM) continue;
    Hit k = world_hit(cam.p); if (k.d < .05f) { if (++camin == 4) { snprintf(s, 80, "d %.2f shape %d", k.d, k.shape); tell(CAMIN, s); } } else camin = 0;
    if (nstep > 20 && vlen(vsub(dc, dp)) > 1.8f && !moved) { snprintf(s, 80, "by %.1f %.1f %.1f", dc.x, dc.y, dc.z); tell(CAMJUMP, s); }
    vec head = V(sk.p.x, sk.p.y + 1.4f, sk.p.z), t = vsub(head, cam.p); bool b = false; int bs = 0; for (int i = 2; i < 9; i++) { Hit z = world_hit(vmad(cam.p, t, i / 10.f)); if (z.d < -.1f) { b = true; bs = z.shape; } } block_ = b ? block_ + 1 : 0; if (block_ == 25) { snprintf(s, 80, "by shape %d", bs); tell(BLOCKED, s); }
} }
static uint32_t pad(void) { static const uint32_t K[] = {B_UP, B_UP | B_LEFT, B_UP | B_RIGHT, B_B, B_B, B_B | B_LEFT, B_X, B_X | B_UP, B_X, B_Y, B_Y | B_DOWN, B_A, B_A | B_LEFT, B_LEFT, B_RIGHT, B_DOWN, 0, 0, B_R, B_L, B_R | B_UP}; return K[rn() % 21]; }
int main(int c, char **a) {
    int part = c > 1 ? atoi(a[1]) : -1; if (c > 2) most = atoi(a[2]); r = 77 + part; world_build(0);
    if (part < 0 || part == 0) for (int e = 0; e < n_edge_fixed; e++) { if (!edges[e].on) continue; for (int k = 0; k < 24; k++) {        // every edge: jump at it, get on it, ride off the end, do nothing about it
        vec A = edges[e].a, B = edges[e].b, d = vnorm(vsub(B, A)), s = cross(V(0, 1, 0), d); float u = rf(), o = (rf() - .5f) * 2; int g = rn() & 1 ? 1 : -1; vec p = vadd(vlerp(A, B, u), vmul(s, o)); p.y += .2f + rf() * 1.2f; vec f = vadd(vmul(d, g), vmul(s, -o * .4f)); world_dirty(); world_near(p); if (world_hit(p).d < .1f) continue;
        begin("edge", p, f, 1 + rf() * 13, M_AIR); sk.air_t = .3f; sk.v.y = rf() * 3 - 1.5f; cheat[C_NOFALL] = k % 6 == 5; go(30, B_X); uint32_t h = k & 3 ? 0 : B_X; go(150, h); go(60, k & 4 ? B_UP : 0); go(16, B_B); go(120, k & 8 ? B_X : 0); cheat[C_NOFALL] = false; } }
    static const float bz[4] = {118, 292, 446, 70}; if (part < 0 || part == 1) for (int i = 0; i < 4; i++) for (int k = 0; k < 400; k++) {                  // under and over each bridge, at every angle
        float z = bz[i] - 24 + rf() * 48, x = (rf() - .5f) * 18, t = rf() * 6.3f; if (i == 3) z = 40 + rf() * 60; valve_open[0] = valve_open[1] = valve_open[2] = 1; bool walk = k % 5 == 4; begin("bridge", V(cut_x(z) + x, -6, z), V(sinf(t), 0, cosf(t)), walk ? 4 : 4 + rf() * 16, walk ? M_WALK : M_ROLL); if (world_hit(sk.p).d < -.2f) continue; cheat[C_SPIDER] = k % 5 == 3;
        for (int q = 0; q < 14; q++) go(10 + rn() % 30, pad()); cheat[C_SPIDER] = false; memset(valve_open, 0, 3); }
    if (part < 0 || part >= 2) for (int k = 0; k < 900; k++) {                                                                                       // anywhere at all
        vec p; do { p = V(rf() * 260 - 130, .1f, rf() * 560 + 20); if (rn() & 1) p = V(cut_x(p.z) + rf() * 60 - 30, .1f, p.z); if (absf(p.x - cut_x(p.z)) < 16) p.y = -5.9f + (absf(p.x - cut_x(p.z)) > 9 ? 6 : 0); world_dirty(); world_near(p); } while (world_hit(p).d < .05f);
        float t = rf() * 6.3f; int ch = part >= 2 ? part - 2 : k % 3; bool walk = k % 4 == 3; begin(ch == 1 ? "spider" : ch == 2 ? "loud" : "anywhere", p, V(sinf(t), 0, cosf(t)), rf() * 12, walk ? M_WALK : M_ROLL); cheat[C_SPIDER] = ch == 1; if (ch == 2) loud_start();
        for (int q = 0; q < 24; q++) go(8 + rn() % 40, ch == 1 && q & 1 ? B_R | B_UP : pad()); cheat[C_SPIDER] = false; }
    int n = 0; for (int i = 0; i < N_BAD; i++) { printf("%s %d, ", NAME[i], bad[i]); n += bad[i]; } printf("in %d runs\n", run_id); return n > 0;
}
