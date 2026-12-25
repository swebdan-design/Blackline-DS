// Plays the skating on this computer, without a DS: scripted button presses, then checks on what happened.
#include "../arm9/sim.h"
#include <stdio.h>
#include <string.h>
static int fails; static uint32_t prev, all; static bool talk; static int modes[8]; static float topy, tops;
#define OK(c, ...) do { bool k_ = (c); printf("%s  ", k_ ? "ok  " : "FAIL"); printf(__VA_ARGS__); printf("\n"); fails += !k_; } while (0)
static void run(float t, uint32_t held) { for (int i = 0; i < (int)(t * 60 + .5f); i++) { sk.ev = 0; sim_step(held, held & ~prev); cam_step(); prev = held; all |= sk.ev; modes[sk.mode]++; if (sk.p.y > topy) topy = sk.p.y; if (sk.spd > tops) tops = sk.spd;
    Hit h = world_hit(sk.p); if (h.d < -1.3f && sk.mode != M_SLAM) { static int n; if (n++ < 12) printf("  inside something: mode %d p %.1f %.1f %.1f d %.2f shape %d cheat %d ride %d\n", sk.mode, sk.p.x, sk.p.y, sk.p.z, h.d, h.shape, cheat[0] ? 0 : cheat[1] ? 1 : cheat[3] ? 3 : cheat[8] ? 8 : 9, ride); fails++; }
    if (sk.p.x != sk.p.x) { printf("NaN\n"); fails++; return; } if (talk && i % 6 == 0) printf("   %d p %6.2f %6.2f %6.2f  spd %5.2f n %.2f %.2f %.2f f %.2f %.2f %.2f v %.1f %.1f %.1f\n", sk.mode, sk.p.x, sk.p.y, sk.p.z, sk.spd, sk.n.x, sk.n.y, sk.n.z, sk.f.x, sk.f.y, sk.f.z, sk.v.x, sk.v.y, sk.v.z); } }
static void at(float x, float y, float z, float fx, float fz, float spd) { sim_init(); pill_on = false; prev = all = 0; topy = -99; tops = 0; memset(modes, 0, sizeof modes); sk.p = V(x, y, z); sk.f = vnorm(V(fx, 0, fz)); sk.spd = spd; cam.yaw = atan2f(fx, fz); cam.p = vmad(sk.p, sk.f, -6); cam.p.y += 3; world_dirty(); }
int main(int argc, char **argv) {
    talk = argc > 1; world_build(0);
    at(-21.5f, 0, 100, 0, 1, 0); run(3, B_UP); OK(sk.spd > 8 && sk.mode == M_ROLL, "pushing gets to %.1f in 3 s", sk.spd);
    { float z = sk.spd; run(4, 0); OK(sk.spd > 6 && sk.spd <= z + 1, "and he keeps himself going: %.1f after 4 s", sk.spd); run(4, B_DOWN); run(2, 0); OK(sk.spd < .5f, "down stops him, and he stays stopped"); }
    at(-21.5f, 0, 96, 0, 1, 8); run(.3f, B_B); run(.05f, 0); run(1.2f, 0); OK(topy > 1.4f && topy < 2.4f && sk.mode == M_ROLL, "ollie clears %.2f and lands", topy);
    at(-21.5f, 0, 96, 0, 1, 8); run(.3f, B_B); run(.05f, B_B | B_Y); run(1.2f, 0); OK((all & EV_CATCH) && sk.mode == M_ROLL && !strcmp(sk.last, "Kickflip"), "kickflip is caught and lands (%s)", sk.last);
    at(-21.5f, 0, 96, 0, 1, 8); run(.3f, B_B); run(.05f, 0); run(.5f, 0); run(.05f, B_Y); run(.4f, 0); OK(all & EV_SLAM, "a flip started too late slams");
    { static const struct { uint32_t k; const char *n; } F[] = {{0, "Kickflip"}, {B_LEFT, "Kickflip"}, {B_RIGHT, "Heelflip"}, {B_DOWN, "Shove-it"}, {B_DOWN | B_LEFT, "Varial flip"}, {B_DOWN | B_RIGHT, "Varial heel"}, {B_UP, "360 shove"}, {B_UP | B_LEFT, "360 flip"}, {B_UP | B_RIGHT, "Laser flip"}}, G[] = {{0, "Indy"}, {B_LEFT, "Melon"}, {B_RIGHT, "Stalefish"}, {B_UP, "Nosegrab"}, {B_DOWN, "Tailgrab"}};
      for (int i = 0; i < 9; i++) { at(-21.5f, 0, 96, 0, 1, 8); run(.3f, B_B); run(.05f, 0); run(.05f, F[i].k | B_Y); for (int k = 0; k < 60 && !(all & EV_CATCH); k++) run(.02f, 0); OK(!strcmp(sk.last, F[i].n) && !(all & EV_SLAM), "Y and a direction: %s (%s)", F[i].n, sk.last); }
      for (int i = 0; i < 5; i++) { at(-21.5f, 0, 96, 0, 1, 8); run(.3f, B_B); run(.12f, 0); run(.05f, G[i].k | B_A); OK(!strcmp(sk.last, G[i].n) && sk.grab, "A and a direction: %s (%s)", G[i].n, sk.last); run(.2f, B_A); run(1, 0); OK(sk.mode == M_ROLL && !(all & EV_SLAM), "  let go and land"); } }
    at(-21.5f, 0, 96, 0, 1, 8); run(.3f, B_B | B_A); run(.3f, B_A); OK(!sk.grab, "a push still held is not a grab");
    at(-22, 0, 170, 0, 1, 8); run(.55f, 0); run(.25f, B_B); run(.05f, 0); sk.f = vnorm(V(.17f, 0, 1)); sk.v.x = 1.6f; run(.8f, 0); OK(!(all & EV_GRIND), "without X there is no grind");
    at(-22, 0, 170, 0, 1, 8); run(.55f, 0); run(.25f, B_B); run(.05f, 0); talk = 0; run(.05f, 0); sk.f = vnorm(V(.17f, 0, 1)); sk.v.x = 1.6f; run(.8f, B_X); OK(all & EV_GRIND, "ollie on to the ledge grinds (%s)", sk.last); talk = argc > 1;
    at(0, -6, 100, 1, .25f, 11.5f); run(.8f, 0); run(3, 0); OK(sk.mode == M_ROLL, "carving the canal at push speed stays on, highest %.2f, now %.1f %.1f", topy, sk.p.x, sk.p.y);
    at(0, -6, 166, 1, .3f, 20); run(5, 0); OK(topy > .8f && modes[M_AIR] > 20 && !(all & EV_SLAM), "vert air above the lip %.2f and back down, slam %d mode %d", topy, !!(all & EV_SLAM), sk.mode);
    at(0, -6, 166, 1, .3f, 20); run(.93f, 0); run(4, 0); float q = sk.spd; OK(q > 2, "keeps speed after landing a vert air: %.1f", q);
    at(0, -6, 140, 1, 0, 20); { for (int i = 0; i < 400 && !(all & EV_POP); i++) run(.02f, 0); all = 0; for (int i = 0; i < 400 && !(all & EV_LAND); i++) run(.02f, 0); bool fk = sk.fakie; run(.05f, B_R); OK(!strcmp(sk.last, "Revert") && sk.fakie != fk, "revert (%s)", sk.last); run(1, 0); OK(!(all & EV_SLAM), "  and rolls on"); }
    at(0, -6, 100, 1, 0, 17); run(8, 0); OK(!(all & EV_SLAM) && modes[M_ROLL] > 200, "straight up, back and forth without a fall");
    { int slams = 0; float hi = 0; for (int k = 0; k < 40; k++) { at(0, -6, 134 + k * 3.5f, k & 1 ? 1 : -1, .1f + k * .02f, 8 + k * .3f); run(6, 0); slams += !!(all & EV_SLAM); if (topy > hi) hi = topy; } OK(slams <= 2, "40 different carves: %d slams, highest %.1f", slams, hi); }
    at(0, -6, 20, 1, .4f, 21); run(3, 0); OK(topy > 3, "carves the pipe up to %.1f", topy);
    at(-19, 0, 205, 1, .2f, 5); run(3, 0); OK(!(all & EV_SLAM) && sk.p.y < -2, "rolls off the lip and drops in, y %.1f", sk.p.y);
    at(87, 0, 224, -1, 0, 15); run(4, 0); OK(topy > 4.2f, "quarter pipe in the Square goes up to %.1f", topy);
    at(-21.5f, 0, 100, 0, 1, 9); run(.05f, B_L); run(.05f, B_L | B_R); run(.1f, 0); OK(sk.mode == M_WALK, "L and R together steps off at speed");
    at(50, 0, 190, 0, 1, 0); run(.1f, 0); run(.05f, B_Y); run(.1f, 0); OK(sk.mode == M_WALK, "steps off the board"); { float z = sk.p.z; run(2, B_UP); OK(sk.p.z > z + 6, "walks %.1f in 2 s", sk.p.z - z); } run(.05f, B_B); run(.2f, 0); OK(!sk.ground, "jumps"); run(1, 0); OK(sk.ground, "lands on foot at y %.2f", sk.p.y); run(.05f, B_Y); OK(sk.mode == M_ROLL, "gets back on");
    at(0, -6, 200, 1, 0, 0); run(.05f, B_Y); run(6, B_UP | B_B); OK(sk.p.y > -.6f && sk.p.x > 15, "climbs out of the canal on foot: %.1f %.1f", sk.p.x, sk.p.y);
    at(90, 0, 150, 0, 1, 0); run(.05f, B_Y); run(5, B_UP); OK(sk.p.y > 2, "walks up the steps to %.1f", sk.p.y);
    at(-21.5f, 0, 303, 0, 1, 0); run(.05f, B_Y); for (int i = 0; i < 12; i++) { run(.08f, i & 1 ? B_L : B_R); } OK(valve_open[0], "turns a valve"); valve_open[0] = 0;
    at(0, -6, 285, 0, 1, 11); run(3, 0); OK((all & EV_SPLASH) && sk.p.y > -1, "deep water puts you back on the bank");
    ride = R_BATH; at(0, -2.3f, 306, 0, 1, 8); run(3, 0); OK(!(all & EV_SPLASH) && absf(sk.p.y - WATER_Y) < .4f, "the bathtub floats at %.1f", sk.p.y); ride = 0;
    cheat[C_SPIDER] = 1; at(-30, 0, 160, 0, 1, 11); run(.3f, B_B); run(.05f, 0); { float z = sk.p.z; for (int i = 0; i < 6; i++) { run(1.0f, B_R | B_UP); run(.3f, B_UP); } OK((all & EV_WEB) && sk.p.z - z > 60, "swings %.0f along the street, highest %.0f", sk.p.z - z, topy); }
    at(0, 0, 200, 1, 0, 0); sk.mode = M_AIR; sk.p = V(3, 30, 200); sk.v = V(0, 0, 5); run(4, 0); OK(!strcmp(sk.last, "Acid drop") || (all & EV_LAND), "acid drop into the canal, speed %.1f", tops); cheat[C_SPIDER] = 0;
    at(-21.5f, 0, 100, 0, 1, 8); loud_start(); OK(sky_edges > 40, "Loud raises %d rails", sky_edges); run(20, B_A | B_UP); OK(!(all & EV_SLAM), "Loud: 20 s without a slam"); at(3, -5.1f, 150, 0, 1, 14); loud_start(); run(.1f, B_B); run(5, B_UP); OK(modes[M_GRIND] > 100, "Loud: rides the raised line for %d steps, highest %.0f", modes[M_GRIND], topy); sk.loud = .01f; run(2, 0); OK(n_edge == n_edge_fixed, "and it ends");
    at(60, 0, 200, 0, 1, 0); run(60, 0); OK(all & EV_OUT, "the guard walks him out of the Square");
    // things that went wrong once
    at(44.8f, 1.2f, 186, 0, 1, 8); sk.mode = M_AIR; sk.air_t = .3f; sk.v = V(0, -1, 8); run(8, B_X); { vec o = sk.p; run(1, B_X); OK(modes[M_GRIND] > 10 && sk.mode != M_AIR && sk.mode != M_GRIND, "X held past the end of a ledge lets go of it (mode %d, moved %.1f)", sk.mode, vlen(vsub(sk.p, o))); }
    at(0, -6, 118, 1, 0, 19); { bool under = false; for (int i = 0; i < 300; i++) { run(.0167f, 0); under |= sk.n.y < -.3f || (sk.p.y > -.9f && absf(sk.p.z - 118) < 8 && absf(sk.p.x) < 15); } OK(!under, "the wall under a bridge does not put him on its underside"); }
    at(-21.5f, 0, 96, 0, 1, 8); run(.3f, B_B); run(.05f, 0); sk.fakie = true; run(.05f, B_LEFT | B_Y); OK(!strcmp(sk.last, "Heelflip"), "riding the other way, left still rolls the board left (%s)", sk.last); run(1, 0);
    at(-21.5f, 0, 96, 0, 1, 8); run(.3f, B_B); run(.05f, 0); run(.05f, B_DOWN | B_RIGHT | B_Y); OK(sk.sdir < 0, "a heelflip brings its shove round the other way"); run(1, 0);
    at(-36, 0, 200, -.93f, .36f, 13); { float near_ = 99, wall = 99; for (int i = 0; i < 110; i++) { run(.0167f, B_UP); wall = minf(wall, world_hit(V(sk.p.x, 1.35f, sk.p.z)).d); if (i > 50) near_ = minf(near_, vlen(vsub(cam.p, sk.p))); } OK(near_ > 2.5f && wall > .3f && !(all & EV_SLAM), "down an alley: the camera keeps %.1f away, and his shoulder %.2f off the wall", near_, wall); }
    at(-20.5f, 1.2f, 180, 0, 1, 8); pill_on = true; pill_i = 0; { float z = sk.p.z; run(2, 0); OK(sk.loud > 0 && sk.p.z > z + 10, "through the pill without stopping: %.0f on", sk.p.z - z); } loud_stop(); pill_i = 0;
    at(-20.6f, 0, 174, 0, 1, 10); run(.13f, 0); run(.23f, B_B); run(1, B_X); OK(!(all & EV_SLAM) && (all & EV_GRIND), "nearly on top of a ledge is on top of it");
    at(-34, 0, 186, -1, 0, 12); run(1, B_UP); OK(sk.mode == M_SLAM && sk.backward && world_hit(sk.p).d > -.1f, "straight into a wall throws him back off it"); run(2.6f, 0); OK(sk.mode == M_ROLL, "  and he gets up again");
    // a monkey at the pad
    uint32_t r = 5; int stuck = 0; for (int c = 0; c < N_CHEAT; c++) { memset(cheat, 0, sizeof cheat); cheat[c] = true; for (int rd = 0; rd < N_RIDE; rd++) { ride = rd; at(-21.5f, 0, 130, 0, 1, 5); pill_on = true; bool t0 = talk; talk = false; vec o = sk.p; float far = 0; for (int i = 0; i < 900; i++) { r = r * 1664525u + 1013904223u; run(.1f + (r >> 28) * .03f, (r >> 8 & 0x3FF) & ((r >> 18 & 0x3FF) | B_UP)); float d = vlen(vsub(sk.p, o)); if (d > far) far = d; } if (far < 20) stuck++; talk = t0; } } OK(stuck == 0, "monkey: %d minutes of random buttons, every cheat and ride, %d stuck", N_CHEAT * N_RIDE * 900 / 60 / 3, stuck);
    printf("%d failures\n", fails); return fails > 0;
}
