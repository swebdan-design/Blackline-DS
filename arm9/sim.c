#include "sim.h"
#include <string.h>
#define DT (1.f / 60)
Skater sk; Line lines[N_LINE]; Tag tags[N_TAG]; bool cheat[N_CHEAT]; int ride; bool opt_catch = true; Guard guard; Camera cam;
const vec pill_at[N_PILL] = {{-20.5f, 1.2f, 190}, {0, -6, 118}, {90, 3.2f, 172}, {-62, 5.2f, 366}, {0, -4.3f, 356}, {0, -6, 20}};
int pill_i; bool pill_on = true;
int sky_edge0, sky_edges;
const char *const ride_name[N_RIDE] = {"Board", "Shopping trolley", "Office chair", "Bathtub", "Sofa"};
// top speed from pushing, one push, turning, pop, rolling drag
static const struct { float top, push, turn, pop, drag; } RD[N_RIDE] = {{13, 2.7f, 2.6f, 1, .2f}, {15, 3, 1.7f, .8f, .1f}, {9, 2.4f, 4.4f, .85f, .5f}, {12, 2.4f, 1.5f, .7f, .15f}, {10, 2.2f, 1.6f, 1.25f, .3f}};
#define G_ 22.f
#define LOUD (sk.loud > 0)
static float grav(void) { return G_ * (cheat[C_MOON] ? .32f : 1) * (LOUD ? .82f : 1); }
static uint32_t rng = 7; static float rnd(void) { rng = rng * 1664525u + 1013904223u; return (rng >> 16) * (1.f / 32768) - 1; }
static bool PL, PR, HL, HR, HU, HD, HA, HB, HX; static uint32_t dn;
#define TAP(b) (dn & (b))
static float pad_x(void) { return (PR ? 1 : 0) - (PL ? 1 : 0); }
static float steer(void) { return (HR ? 1 : 0) - (HL ? 1 : 0); }                // the shoulders lean

// ---------------------------------------------------------------- the line
static void line_point(void) {
    Line *l = &sk.now; int16_t q[3] = {(int16_t)(sk.p.x * 32), (int16_t)(sk.p.y * 32), (int16_t)(sk.p.z * 32)};
    if (l->n) { int16_t *o = l->p[l->n - 1]; int a = q[0] - o[0], b = q[1] - o[1], c = q[2] - o[2]; if (a * a + b * b + c * c < 56 * 56) return; if (a * a + b * b + c * c > 400 * 400) { sk.in_line = false; l->n = 0; return; } }
    if (l->n >= LINE_PTS) { for (int i = 1; i < LINE_PTS / 2; i++) memcpy(l->p[i], l->p[i * 2], 6); l->n = LINE_PTS / 2; }     // long lines keep every other point
    memcpy(l->p[l->n++], q, 6);
}
static void trick(const char *s) {
    strncpy(sk.last, s, sizeof sk.last - 1); sk.last_t = 2.2f; sk.ev |= EV_TRICK; sk.idle = 0;
    if (!sk.in_line) { sk.in_line = true; sk.tricks = 0; memset(&sk.now, 0, sizeof sk.now); }
    sk.tricks++; size_t n = strlen(sk.now.name), k = strlen(s); if (n + k + 2 < sizeof sk.now.name) { if (n) { sk.now.name[n++] = ' '; sk.now.name[n++] = ' '; } strcpy(sk.now.name + n, s); }
    if (LOUD) sk.loud = minf(90, sk.loud + 1.5f);
}
static void line_end(bool ok) {
    if (sk.in_line && ok && sk.tricks >= 2 && sk.now.n > 3) {
        int w = 0; for (int i = 1; i < N_LINE; i++) if (lines[i].tricks < lines[w].tricks) w = i;     // the best four stay
        sk.now.tricks = sk.tricks > 250 ? 250 : sk.tricks; if (sk.now.tricks >= lines[w].tricks) { lines[w] = sk.now; sk.ev |= EV_LINE; }
        if (guard.state == 1 && vlen(vsub(guard.p, sk.p)) < 14) { guard.state = 2; guard.t = 40; sk.ev |= EV_NOD; }
    }
    sk.in_line = false; sk.now.n = 0; sk.tricks = 0;
}
static void caught(void);
static void slam(void) {
    if (sk.mode == M_SLAM) return;
    vec v = sk.mode == M_ROLL || sk.mode == M_GRIND ? vmul(sk.f, sk.spd) : sk.v;
    if (LOUD || cheat[C_NOFALL] || cheat[C_SPIDER]) {                                                  // bounce, and keep going
        caught(); sk.vert = false; if (sk.mode == M_ROLL || sk.mode == M_GRIND) sk.p.y += .1f; sk.mode = M_AIR; sk.air_t = 0; sk.v = V(v.x * .8f, 7, v.z * .8f); sk.n = V(0, 1, 0); sk.ev |= EV_LAND; return;
    }
    line_end(false); sk.mode = M_SLAM; sk.slam_t = 0; sk.backward = false; sk.ev |= EV_SLAM; sk.v = vmul(v, .75f); if (sk.v.y > 3) sk.v.y = 3; sk.body = vadd(sk.p, V(sk.f.x, 2.2f, sk.f.z)); sk.body_v = V(rnd() * 4, 4, rnd() * 4); sk.man_on = 0; caught();
}
static void slam_off(vec n) { slam(); if (sk.mode != M_SLAM) return; sk.v = vmad(sk.v, n, -dot(sk.v, n)); sk.v = vmad(vmul(sk.v, .6f), n, 3); sk.v.y = 1.5f; sk.body_v = vadd(vmul(n, 3.5f), V(0, 3, 0)); sk.backward = dot(sk.f, n) < 0; }      // into a wall: thrown back off it
static void place(vec p, vec f, int mode) { sk.p = p; sk.f = vnorm(V(f.x, 0, f.z)); sk.n = V(0, 1, 0); sk.v = V(0, 0, 0); sk.spd = 0; sk.mode = mode; sk.vert = sk.fakie = false; caught(); sk.load = sk.man = sk.push_t = sk.slide = sk.skid = sk.wind = sk.spin = sk.spin_v = 0; sk.man_on = sk.grab = 0; sk.air_t = sk.revert = 0; sk.rest = true; sk.face = atan2f(sk.f.x, sk.f.z); sk.line_t = 0; world_near(p); }
static void go_mark(void) { line_end(false); place(sk.mark, sk.mark_f, sk.mode == M_WALK ? M_WALK : M_ROLL); vec b = vmad(sk.p, sk.f, -7); cam.p = V(b.x, b.y + 3.2f, b.z); }

// ---------------------------------------------------------------- pop and flips
static void caught(void) { sk.roll = sk.roll_v = sk.shove = sk.shove_v = sk.roll_to = sk.shove_to = sk.flip_t = 0; sk.kicks = sk.shoves = 0; }
static void to_air(vec v) { sk.v = v; sk.mode = M_AIR; sk.air_t = 0; caught(); sk.vert = false; sk.man_on = 0; sk.spin = sk.spin_v = 0; sk.push_t = 0; sk.slide = sk.skid = sk.revert = 0; sk.fresh = false; }
static const char *flip_name(void) {
    int k = sk.kicks, s = sk.shoves; if (!k) return s == 1 ? "Shove-it" : s == 2 ? "360 shove" : "540 shove"; if (!s) return k == 1 ? "Kickflip" : k == -1 ? "Heelflip" : k > 0 ? k == 2 ? "Double kickflip" : "Triple kickflip" : k == -2 ? "Double heelflip" : "Triple heelflip";
    if (k > 1 || k < -1) return "Nightmare flip"; return k > 0 ? s == 1 ? "Varial flip" : s == 2 ? "360 flip" : "540 flip" : s == 1 ? "Varial heel" : s == 2 ? "Laser flip" : "540 heel";
}
// each press adds a turn: kick and heel round the long way, shove flat. More turns take longer, so they need more air
static void flip(int k) {                                                // 1 kick, 2 heel, 3 shove
    bool first = !sk.kicks && !sk.shoves; if (k == 3) { if (sk.shoves > 2) return; if (!sk.shoves) sk.sdir = sk.kicks < 0 ? -1 : 1; sk.shoves++; } else { int d = k == 1 ? 1 : -1; if (sk.kicks * d < 0 || sk.kicks * d > 2) return; sk.kicks += d; }
    sk.roll_to = sk.kicks * 2 * PI; sk.shove_to = sk.shoves * PI; sk.flip_t = (first ? .4f : maxf(sk.flip_t, .12f) + .13f) * (LOUD ? .8f : 1);
    sk.roll_v = (sk.roll_to - sk.roll) / sk.flip_t; sk.shove_v = (sk.shove_to - sk.shove) / sk.flip_t; strncpy(sk.last, flip_name(), sizeof sk.last - 1); sk.last_t = 2.2f; sk.idle = 0;
}
// Y with a direction. The board rolls the way you press, so left is a kickflip when his chest faces right, and a heelflip when he is riding the other way round.
// None: kickflip. Down: shove-it, with either for a varial. Up: twice as much shove
static void flip_pad(void) {
    bool other = sk.fakie != sk.goofy; int k = PR ? other ? 1 : 2 : PL ? other ? 2 : 1 : !(HU || HD) ? 1 : 0, s = HD ? 1 : HU ? 2 : 0; if (k) flip(k); while (s--) flip(3);
}
static void catch_(void) { char n[24]; strcpy(n, flip_name()); caught(); sk.ev |= EV_CATCH; trick(n); }
static void pop(float power, bool f, bool nollie) {
    float up = (4.9f + 3.5f * power) * RD[ride].pop * (cheat[C_SPIDER] ? 2.1f : 1) * (LOUD ? 1.25f : 1) * (cheat[C_MOON] ? .85f : 1); vec v = sk.mode == M_GRIND || sk.mode == M_ROLL ? vmul(sk.f, sk.spd) : sk.v, n = sk.n;
    if (n.y < .5f) { up *= .45f; } else n = vnorm(vadd(n, V(0, 1, 0)));
    if (sk.mode == M_GRIND) { vec s = cross(V(0, 1, 0), sk.f); v = vmad(v, s, clampf(steer() + pad_x(), -1, 1) * 3.2f); n = V(0, 1, 0); }
    float w = sk.wind; sk.p = vmad(sk.p, n, .08f); to_air(vmad(v, n, up)); sk.spin_v = w * 4.5f; sk.ev |= EV_POP; sk.load = 0;
    if (f) flip_pad(); else if (nollie) trick("Nollie");
}

// He is as wide as his shoulders, so walls stop those and not just the wheels. Low ledges pass underneath, and thin posts only count if he hits them square on
static bool shoulder(Hit *w) {
    if (LOUD || sk.vert || sk.n.y < .8f) return false; *w = world_hit(V(sk.p.x, sk.p.y + 1.35f, sk.p.z)); if (w->d >= .45f || w->kind != K_FLAT || absf(w->n.y) > .3f) return false;
    if (w->shape >= 0 && shapes[w->shape].hx < .35f && shapes[w->shape].hz < .35f) return false; sk.p = vmad(sk.p, w->n, minf(.45f - w->d, .25f)); return true;
}
// ---------------------------------------------------------------- rolling
static void leave_lip(void) {                                          // off the top of a curved wall
    vec w = vnorm(V(sk.n.x, 0, sk.n.z)); vec v = vmul(sk.f, sk.spd);
    if ((HL || HR) && !HB) { to_air(V(-w.x * 4.5f + v.x * .8f, 3.4f, -w.z * 4.5f + v.z * .8f)); sk.p = vmad(sk.p, w, -.2f); sk.p.y += .15f; sk.n = V(0, 1, 0); sk.f = vnorm(V(v.x - w.x * 6, 0, v.z - w.z * 6)); return; }
    float lip = sk.p.y, out = dot(v, w); v = vadd(vmad(v, w, -out), vmul(w, .55f)); float held = sk.load; if (HB && held > .08f) v.y += 2.6f * minf(1, held * 3);
    to_air(v); sk.vert = true; sk.wall = w; sk.lip = lip; sk.up0 = maxf(v.y, .5f); sk.n = w; sk.load = 0; sk.ev |= EV_POP;
}
static void roll(void) {
    float s = pad_x() * (HB ? .4f : 1); bool ice = cheat[C_ICE], board = ride == R_BOARD;
    // hold B to load the tail, let go to pop. A flip button pops at once, with the flip
    sk.wind += ((HB ? pad_x() : 0) - sk.wind) * minf(1, DT * 10);
    if (HB) sk.load += DT; else if (sk.load > 0) { pop(clampf(sk.load / .26f, .45f, 1), false, HL); return; }
    if (HB && board && TAP(B_Y)) { pop(clampf(sk.load / .26f, .6f, 1), true, false); return; }
    // push: the speed comes while the foot is on the ground, not before
    const float top = RD[ride].top * (LOUD ? 1.5f : 1); float was = sk.push_t;
    // he keeps himself rolling. Up or A pushes on to full speed. Down brakes, and once stopped he stays stopped
    if (HA || HU || sk.spd > 3) sk.rest = false; else if (HD && sk.spd < .5f) sk.rest = true;
    float full = HA || HU ? top : sk.rest || HD ? 0 : top * .72f; bool want = sk.spd < full - (was > 0 ? .4f : HA || HU ? .4f : 1.6f) && !HB && sk.n.y > .75f && !sk.man_on && !HL && !HR;
    if (HA && cheat[C_ROCKET]) { sk.push_t = 0; sk.spd += 16 * DT; if (sk.spd > 34) sk.spd = 34; }
    else if (sk.push_t > 0 || want) {
        sk.push_t += DT / PUSH_TIME; if (was < PUSH_ON && sk.push_t >= PUSH_ON) sk.ev |= EV_PUSH; if (HB) sk.push_t = maxf(sk.push_t, .88f);
        if (sk.push_t > PUSH_ON && sk.push_t < PUSH_OFF && sk.spd < top) sk.spd = minf(top, sk.spd + RD[ride].push * (LOUD ? 1.6f : 1) / ((PUSH_OFF - PUSH_ON) * PUSH_TIME) * DT);
        if (sk.push_t > .84f && was <= .84f && want) sk.push_t = .12f; else if (sk.push_t >= 1) sk.push_t = 0;
    }
    // off a wall and L or R at once: swing the board round and the line goes on
    if (sk.revert > 0) { sk.revert -= DT; if (TAP(B_L | B_R) && board && sk.n.y > .1f) { sk.skid = TAP(B_R) ? PI : -PI; sk.fakie ^= 1; sk.revert = -.45f; sk.push_t = 0; trick("Revert"); } } else if (sk.revert < 0) sk.revert = minf(0, sk.revert + DT);
    // L, R or down: turn the board across and slide
    { bool br = (HL || HR || (HD && !sk.man_on)) && !HB && !sk.revert && sk.n.y > .8f; float to = br && sk.spd > 1 && board ? s < 0 ? -1 : s > 0 ? 1 : sk.slide < 0 ? -1 : 1 : 0; sk.slide += (to - sk.slide) * minf(1, DT * 11); if (br) { sk.spd = maxf(0, sk.spd - (6 + 7 * absf(sk.slide)) * DT); s *= 1.5f; } }
    sk.skid += -sk.skid * minf(1, DT * (sk.revert < 0 ? 9 : 13));
    // manual: flick up then down. Down then up, for the nose
    sk.flick_t = maxf(0, sk.flick_t - DT); int fl = TAP(B_UP) ? 1 : TAP(B_DOWN) ? 2 : 0;
    if (fl) { if (sk.flick_t > 0 && sk.flick == 3 - fl && !sk.man_on && sk.n.y > .97f && sk.spd > 2 && !HB && board) { sk.man_on = fl == 2 ? 1 : -1; sk.man = .1f; sk.man_v = 0; sk.push_t = 0; trick(fl == 2 ? "Manual" : "Nose manual"); fl = 0; } sk.flick = fl; sk.flick_t = fl ? .32f : 0; }
    if (sk.man_on && sk.n.y < .9f) sk.man_on = 0;
    if (sk.man_on) { float in = (HD ? 1 : 0) - (HU ? 1 : 0); sk.man_v += (sk.man * 4 + in * 5 + rnd() * 1.3f) * DT; sk.man_v *= .98f; sk.man += sk.man_v * DT; sk.idle = 0; if (absf(sk.man) > 1) { bool over = sk.man * sk.man_on > 0; sk.man_on = 0; if (over && sk.spd > 5) { slam(); return; } } if (sk.spd < 1) sk.man_on = 0; }
    // slope, drag, carving
    float g = grav(); sk.spd -= g * sk.f.y * DT; vec side = cross(sk.n, sk.f);
    if (sk.n.y < .93f) { float down = -side.y; vec f = vturn(sk.f, sk.n, down * g * DT / maxf(sk.spd, 2.2f) * .55f); sk.f = f; if (HB && absf(sk.f.y) > .1f && sk.f.y < 0) sk.spd += 4 * DT; if (!HB && sk.crouch > .02f && sk.f.y > .1f) sk.spd += 9 * DT; }
    { float d = (RD[ride].drag + absf(sk.spd) * .018f) * DT * (sk.n.y > .5f ? 1 : .4f) * (ice ? .1f : 1); sk.spd = sk.spd > d ? sk.spd - d : sk.spd < -d ? sk.spd + d : 0; }      // drag stops him, it never sends him back
    if (sk.spd < 0) { sk.f = vmul(sk.f, -1); sk.spd = -sk.spd; sk.fakie ^= 1; }
    sk.kick += ((sk.spd < 2 && s && board && !HB ? 1 : 0) - sk.kick) * minf(1, DT * 10); sk.lean += (s - sk.lean) * minf(1, DT * (ice ? 2 : 9)); float w = sk.lean * RD[ride].turn * (sk.spd < 1 ? 1.1f : 1 - minf(.45f, sk.spd * .025f)); sk.f = vnorm(vturn(sk.f, sk.n, w * DT));
    sk.crouch += ((HB ? 1 : 0) - sk.crouch) * minf(1, DT * 12);
    // move, then see what is under the wheels
    vec o = sk.p; sk.p = vmad(sk.p, sk.f, sk.spd * DT);
    { Hit w; if (shoulder(&w)) { float into = -dot(sk.f, w.n); if (into > .02f) { if (into * sk.spd > 6.5f) { slam_off(w.n); return; } vec t = vmad(sk.f, w.n, into); float keep = vlen(t); sk.f = keep > .25f ? vnorm(t) : vnorm(vadd(vmul(w.n, .3f), t)); sk.spd *= keep * (into > .15f ? .8f : 1); if (sk.spd < 1) sk.rest = true; } } }
    Hit h = world_hit(sk.p); float turn = dot(h.n, sk.n);
    if (sk.n.y < .6f && sk.f.y > 0 && sk.p.y < 0) { Hit u = world_hit(V(sk.p.x, sk.p.y + 1, sk.p.z)); if (u.n.y < -.5f && u.kind == K_FLAT) h = u; }
    if (h.kind == K_FLAT && h.n.y < -.5f && sk.n.y < .6f && h.d < .12f) { sk.p = o; sk.f.y = -absf(sk.f.y); sk.f = vnorm(vsub(sk.f, vmul(sk.n, dot(sk.f, sk.n)))); sk.spd *= .7f; sk.push_t = 0; return; }      // the underside of a bridge sends him back down
    if (sk.n.y < .3f && sk.f.y > .2f && h.n.y - sk.n.y > .3f) { leave_lip(); return; }
    if (turn < .5f && h.d < .06f) {
        float into = -dot(vmul(sk.f, sk.spd), h.n);
        if (sk.n.y > .8f && h.n.y < .5f && into > 0) {                                // ran into something upright
            if (LOUD && sk.spd > 4) { vec along = vsub(sk.f, vmul(h.n, dot(sk.f, h.n))); sk.wall = h.n; sk.mode = M_WALL; sk.air_t = 0; sk.n = h.n; along.y += .9f; sk.f = vnorm(along); sk.v = vmul(sk.f, maxf(sk.spd, 9)); trick("Wall ride"); sk.tag_n = sk.tag_seq = 0; sk.tag_t = 0; sk.p = vmad(o, h.n, .05f); return; }
            sk.p = o; vec t = vsub(sk.f, vmul(h.n, dot(sk.f, h.n))); float keep = vlen(t); if (into > 6.5f) { slam_off(h.n); return; } if (keep > .25f) sk.f = vnorm(t); else sk.f = vnorm(vadd(vmul(h.n, .3f), t)); sk.spd *= keep * .7f; if (sk.spd < 1) sk.rest = true; h = world_hit(sk.p); if (h.n.y < .5f) sk.p = vmad(sk.p, h.n, .06f); return;
        }
    }
    float slack = .07f + (sk.spd < 5 && h.n.y > .3f ? .3f : 0);
    if (h.d > slack || (h.d > .01f && turn < .2f)) { vec v = vmul(sk.f, sk.spd);
        // rolling over a lip from the street: drop in instead of falling
        if (sk.n.y > .9f && sk.p.y > -1 && h.kind == K_CURVE && h.n.y < .99f) { vec w = vnorm(V(h.n.x, 0, h.n.z)); float a = dot(v, w); if (a > .3f && a < 9) { vec q = vmad(sk.p, w, .1f); q.y -= .35f; Hit k = world_hit(q); if (k.kind == K_CURVE && k.d < 1) { sk.p = vmad(q, k.n, -k.d); sk.n = k.n; vec t = vadd(V(0, -a, 0), vmad(v, w, -a)); sk.f = vnorm(vsub(t, vmul(k.n, dot(t, k.n)))); sk.spd = maxf(vlen(v), 2.5f); return; } } }
        to_air(v); return; }
    sk.p = vmad(sk.p, h.n, -h.d); sk.n = vnorm(vlerp(sk.n, h.n, turn < .95f ? .6f : 1)); sk.f = vnorm(vsub(sk.f, vmul(sk.n, dot(sk.f, sk.n))));
    if (sk.n.y < -.15f && sk.spd * sk.spd < grav() * -sk.n.y * 9) { to_air(vmul(sk.f, sk.spd)); return; }    // too slow to stay on the ceiling
    if (sk.in_line) { sk.idle += DT; if (sk.idle > 1.5f && !sk.man_on && sk.n.y > .9f) line_end(true); }
}

// ---------------------------------------------------------------- in the air
static int grind_try(void) {
    float t; vec c; if (sk.air_t < .12f || sk.v.y > 2.5f || sk.again > 0) return 0; bool ask = HX || LOUD; if (sk.vert && !HX) return 0;      // X reaches for the edge. Without it only a rail right underneath will do
    float reach = LOUD ? 2.6f : HX ? 1.15f : ride == R_BOARD ? .4f : .75f; int e = edge_find(sk.p, reach, &t, &c); if (e < 0 || (!ask && ride == R_BOARD && edges[e].kind != E_RAIL)) return 0;
    if (!LOUD && (sk.p.y < c.y - (HX ? .6f : .35f) || (edges[e].kind == E_COPING && !HX && c.y < 1))) return 0;
    if ((sk.kicks || sk.shoves) && sk.flip_t > .1f) return 0;
    vec d = vnorm(vsub(edges[e].b, edges[e].a)); float a = dot(sk.v, d), s = vlen(V(sk.v.x, 0, sk.v.z)); if (absf(a) < 1.5f && !LOUD) return 0; if ((a < 0 ? t : 1 - t) * vlen(vsub(edges[e].b, edges[e].a)) < .6f) return 0;      // nothing left of it to ride: this is how he used to hang off the end for ever
    if (absf(a) < .35f * s && !LOUD) return 0;
    sk.edge = e; sk.et = t; sk.gdir = a < 0 ? -1 : 1; float across = dot(cross(V(0, 1, 0), d), sk.f) * sk.gdir, fwd = dot(d, sk.f) * sk.gdir; sk.gyaw = atan2f(-across, fwd); sk.spd = maxf(absf(a), minf(s, 14) * .9f); if (LOUD) sk.spd = maxf(sk.spd, 11);
    float q = absf(sk.gyaw); bool board = q > .75f && q < 2.4f; sk.gkind = board ? 3 : HU ? 1 : HD ? 2 : q > .22f && q < .75f ? 4 : 0; if (!board) sk.gyaw = sk.gkind == 4 ? (sk.gyaw > 0 ? .38f : -.38f) : 0; else sk.gyaw = sk.gyaw > 0 ? PI / 2 : -PI / 2; sk.fakie = q > 2.4f ? !sk.fakie : sk.fakie;
    if (sk.kicks || sk.shoves) catch_(); sk.mode = M_GRIND; sk.bal = rnd() * .15f; sk.bal_v = 0; sk.p = c; sk.grab = 0; sk.vert = false; sk.ev |= EV_GRIND; trick(grind_name()); sk.load = 0; return 1;
}
const char *grind_name(void) { static const char *const n[] = {"50-50", "Nosegrind", "5-0", "Boardslide", "Crooked"}; return n[sk.gkind]; }
const char *grab_name(void) { static const char *const n[] = {"", "Indy", "Melon", "Nosegrab", "Tailgrab", "Stalefish"}; return n[sk.grab]; }
// a bridge or a ceiling stops his head, not just his feet
static void head_bump(void) { if (sk.v.y <= 0) return; Hit u = world_hit(V(sk.p.x, sk.p.y + 2.2f, sk.p.z)); if (u.n.y < -.5f && u.d < .25f) { sk.v.y = -.5f; if (u.d < 0) sk.p.y += maxf(u.d, -.5f); } }
static void swing_try(void);
static void air(void) {
    float g = grav(); sk.air_t += DT; sk.again = maxf(0, sk.again - DT); sk.v.y -= g * DT; if (cheat[C_ROCKET] && HA) { sk.v.y += (g + 9) * DT; sk.v = vmad(sk.v, sk.f, 12 * DT); }
    float s = pad_x() + (HR && !cheat[C_SPIDER] ? 1 : 0) - (HL ? 1 : 0); s = clampf(s, -1.35f, 1.35f); bool spider = cheat[C_SPIDER], flying = sk.kicks || sk.shoves, grab; if (TAP(B_A)) sk.fresh = true; grab = HA && sk.fresh && ride == R_BOARD && !flying; int fl = TAP(B_UP) ? 1 : TAP(B_DOWN) ? 2 : 0; sk.flick_t = maxf(0, sk.flick_t - DT); if (fl) { sk.flick = fl; sk.flick_t = .32f; }
    if (spider && HR && sk.air_t > .12f && sk.again <= 0) { sk.afoot = false; swing_try(); if (sk.mode == M_SWING) return; }
    if (grab) { if (!sk.grab && sk.air_t > .1f) { sk.grab = HU ? 3 : HD ? 4 : PL ? 2 : PR ? 5 : 1; trick(grab_name()); } sk.grab_t += DT; } else { sk.grab = 0; sk.grab_t = 0; }
    // spin: it takes a moment to get going, and with nothing held he looks for the nearest way to land straight
    { float most = LOUD || spider ? 9 : 6.6f, to = s * most, k = 7; if (!s) { float goal = floorf(sk.spin / PI + .5f + sk.spin_v * .05f) * PI; to = clampf((goal - sk.spin) * 9, -most, most); k = 13; } sk.spin_v += (to - sk.spin_v) * minf(1, DT * k); }
    float rate = sk.spin_v; sk.lean += (clampf(rate / 6, -1, 1) - sk.lean) * .2f; sk.spin += rate * DT;
    if (!grab && ride == R_BOARD && TAP(B_Y)) flip_pad();
    if (sk.kicks || sk.shoves) { bool hand = TAP(B_DOWN) || TAP(B_B); sk.flip_t -= DT; sk.roll += sk.roll_v * DT; sk.shove += sk.shove_v * DT; if (sk.flip_t <= 0 && (opt_catch || LOUD || ride != R_BOARD)) catch_(); else if (hand && absf(wrapf(sk.roll)) < .9f && sk.flip_t < .1f) catch_(); }
    if (sk.vert) {                                                       // turn over the top and look back down the wall
        vec up = V(0, 1, 0), side = cross(sk.wall, up); float along = dot(sk.v, side), k = clampf((sk.up0 - sk.v.y) / (2 * sk.up0), 0, 1), dir = along < 0 ? -1 : 1, a = ease(k) * PI * dir;
        a += sk.spin; sk.f = vadd(vmul(up, cosf(a)), vmul(side, sinf(a))); sk.n = sk.wall;
    } else sk.f = vnorm(vturn(sk.f, sk.n, rate * DT));
    if (cheat[C_SPIDER] && !sk.vert && sk.v.y < -4 && sk.p.y > -5 && sk.p.z > PIPE_END + 3) {        // acid drop: lean into the nearest curved wall
        float X = sk.p.x - cut_x(sk.p.z), w = X < 0 ? -15.4f : 15.4f; if (absf(X) < 19) { sk.v.x += ((w - X) * 4 - sk.v.x) * minf(1, 5 * DT); } }
    if (!sk.vert) head_bump(); vec o = sk.p; sk.p = vmad(sk.p, sk.v, DT); if (grind_try()) return;
    { Hit w; if (shoulder(&w)) { float into = -dot(sk.v, w.n); if (into > 0) { sk.v = vmad(sk.v, w.n, into * 1.1f); if (into > 9.5f) { slam_off(w.n); return; } } } }
    Hit h = world_hit(sk.p); if (sk.vert && sk.p.y > sk.lip - .05f && h.shape != -2 && dot(h.n, sk.wall) > -.2f && h.d > -.4f) return;
    if (!sk.vert) { vec to = V(0, 1, 0); if (h.d < 2.6f && dot(sk.v, h.n) < 0 && h.kind == K_CURVE) to = h.n; float k = h.d < 2.6f ? .16f : .05f; sk.n = vnorm(vlerp(sk.n, to, k)); sk.f = vnorm(vsub(sk.f, vmul(sk.n, dot(sk.f, sk.n)))); }
    if (h.d > .03f || dot(sk.v, h.n) > 0) return;
    float hitv = -dot(sk.v, h.n);
    if (h.n.y < .35f && h.kind != K_CURVE) {                              // a wall
        if (sk.v.y > -4 && !sk.vert) for (float u = .08f; u < .4f; u += .08f) { Hit q = world_hit(V(sk.p.x - h.n.x * .15f, sk.p.y + u, sk.p.z - h.n.z * .15f)); if (q.d > 0) { sk.p.y += u; sk.v.y = maxf(sk.v.y, .5f); return; } }      // so nearly over it that he is over it
        sk.p = vmad(h.d < -.5f ? o : sk.p, h.n, .05f - minf(h.d, 0)); if (LOUD || (cheat[C_SPIDER] && !HR)) { if (LOUD) { vec al = vsub(sk.v, vmul(h.n, dot(sk.v, h.n))); al.y = maxf(al.y * .3f, 4); sk.wall = h.n; sk.n = h.n; sk.mode = M_WALL; sk.air_t = 0; sk.f = vnorm(al); sk.v = vmul(sk.f, maxf(vlen(al), 10)); trick("Wall ride"); sk.tag_n = sk.tag_seq = 0; sk.tag_t = 0; return; } }
        sk.v = vmad(sk.v, h.n, hitv * 1.3f); if (hitv > 9.5f) slam_off(h.n); return;
    }
    // landing
    sk.p = vmad(sk.p, h.n, -h.d); vec t = vmad(sk.v, h.n, hitv); float sp = vlen(t); vec f = vnorm(vsub(sk.f, vmul(h.n, dot(sk.f, h.n)))), td = sp > .6f ? vmul(t, 1 / sp) : f; float c = dot(f, td), left = !sk.kicks && !sk.shoves ? 0 : maxf(absf(wrapf(sk.roll)), absf(wrapf(sk.shove * 2)) * .5f);
    bool safe = LOUD || cheat[C_SPIDER] || cheat[C_NOFALL]; sk.n = h.n; bool sideways = absf(c) < .5f && sp > 3.2f && ride == R_BOARD;
    if (!safe && (left > 1.1f || hitv > 16.5f || sideways)) { slam(); return; }
    if (cheat[C_SPIDER] && hitv > 6 && h.kind == K_CURVE) { sp = minf(30, vsqrt(sp * sp + hitv * hitv)); trick("Acid drop"); }
    if (sk.kicks || sk.shoves) catch_();
    int half = (int)((absf(sk.spin) + .6f) / PI); if (half) { static const char *const S_[] = {"180", "360", "540", "720", "900"}; trick(S_[half > 5 ? 4 : half - 1]); }
    { vec g = c < 0 ? vmul(f, -1) : f; sk.skid = sp > .6f ? atan2f(dot(cross(td, g), h.n), dot(td, g)) : 0; } if (c < 0) sk.fakie ^= 1; sk.f = td; sk.spd = sp * (left > .5f || sk.grab_t > .1f ? .6f : 1); sk.push_t = sk.slide = sk.wind = 0; if (sk.spd < .3f) sk.f = c < 0 ? vmul(f, -1) : f;
    sk.mode = M_ROLL; sk.land_t = clampf(hitv / 12, .15f, 1); caught(); sk.grab = 0; sk.revert = sk.vert ? .4f : 0; sk.vert = false; sk.idle = 0; sk.load = HB ? .01f : 0; sk.still = 0; sk.ev |= EV_LAND;
}

// ---------------------------------------------------------------- grinding
static void grind(void) {
    Edge *e = &edges[sk.edge]; vec d = vsub(e->b, e->a); float L = vlen(d); d = vmul(d, 1 / L); sk.air_t += DT; sk.idle = 0;
    float rough = LOUD ? -4 : (e->kind == E_LEDGE ? 3.4f : 1.3f) * (1 - e->wear * (.75f / 255)); sk.spd -= (rough + (LOUD ? 0 : grav() * d.y * sk.gdir)) * DT; if (LOUD) sk.spd = minf(sk.spd, 24);
    if (e->kind == E_LEDGE && e->wear < 255 && ((int)(sk.air_t * 60) % 6) == 0) e->wear++;                             // ledges get faster the more they are used
    if (LOUD) sk.loud = minf(90, sk.loud + 2.2f * DT);
    float in = clampf(steer() + (HB ? 0 : pad_x()), -1, 1); sk.bal_v += (sk.bal * 4.2f + in * 5 + rnd() * 1.7f) * DT; sk.bal_v *= .985f; sk.bal += sk.bal_v * DT; if (LOUD || cheat[C_NOFALL]) sk.bal *= .9f;
    if (absf(sk.bal) > 1) { vec s = cross(V(0, 1, 0), sk.f); float k = sk.bal > 0 ? 1 : -1; vec v = vadd(vmul(sk.f, sk.spd), vmul(s, k * 2.5f)); v.y = 1; sk.p = vmad(sk.p, s, k * .3f); to_air(v); sk.again = .5f; if (sk.spd > 7) slam(); return; }
    sk.et += sk.spd * DT / L * sk.gdir; sk.f = vmul(d, sk.gdir); sk.n = V(0, 1, 0);
    if (HB) sk.load += DT; else if (sk.load > 0) { float l = sk.load; pop(clampf(l / .28f, .4f, 1), false, false); sk.again = .28f; return; }
    if (HB && ride == R_BOARD) { if (TAP(B_Y)) { pop(clampf(sk.load / .28f, .5f, 1), true, false); sk.again = .28f; return; } }
    if (sk.et < 0 || sk.et > 1) {                                         // the end: carry on to the next piece if there is one
        vec end = sk.et < 0 ? e->a : e->b, look = vmad(end, sk.f, .35f), c; float t; e->on = 0; int k = edge_find(look, .5f, &t, &c); e->on = 1;
        if (k >= 0) { vec q = vnorm(vsub(edges[k].b, edges[k].a)); float a = dot(q, sk.f); if (absf(a) > .6f && (a < 0 ? t : 1 - t) * vlen(vsub(edges[k].b, edges[k].a)) > .3f) { sk.edge = k; sk.et = t; sk.gdir = a < 0 ? -1 : 1; sk.p = c; return; } }
        vec v = vmul(sk.f, sk.spd); v.y += 1.2f; sk.p = vadd(end, vmul(sk.f, .1f)); sk.p.y += .03f; to_air(v); sk.again = .2f; return;
    }
    sk.p = vmad(e->a, d, sk.et * L); { Hit k = world_hit(V(sk.p.x, sk.p.y + .7f, sk.p.z)); if (k.d < -.1f) { sk.p = vmad(sk.p, k.n, .3f); to_air(vmad(vmul(sk.f, -1.5f), k.n, 2)); sk.again = .5f; return; } }      // something stands in the way
    if (sk.spd < .6f) { vec s = cross(V(0, 1, 0), sk.f); sk.p = vmad(sk.p, s, sk.bal > 0 ? .4f : -.4f); to_air(V(0, .5f, 0)); sk.again = .5f; }
}

// ---------------------------------------------------------------- riding a wall, when Loud
static void wall(void) {
    sk.air_t += DT; sk.idle = 0; sk.loud = minf(90, sk.loud + 1.5f * DT); sk.v.y -= 5.5f * DT; if (HU) sk.v.y += 4.5f * DT; vec o = sk.p; sk.p = vmad(sk.p, sk.v, DT); Hit h = world_hit(sk.p); sk.f = vnorm(sk.v); sk.n = vnorm(vlerp(sk.n, h.n.y < .5f ? h.n : sk.n, .3f));
    static const uint16_t key[4] = {B_UP, B_RIGHT, B_DOWN, B_LEFT}; sk.tag_t += DT; if (!sk.tag_n) { sk.tag_n = 4; sk.tag_seq = (int)((rnd() + 1) * 127) & 255; }        // four presses, two bits each
    if (sk.tag_n > 0 && TAP(key[sk.tag_seq & 3])) { sk.tag_seq >>= 2; if (--sk.tag_n == 0) { static int next; Tag *t = &tags[next++ % N_TAG]; *t = (Tag){sk.p, sk.wall, 1, (uint8_t)(next & 1)}; sk.tag_n = -1; sk.loud = minf(90, sk.loud + 10); sk.ev |= EV_TAG; trick("Tag"); } }
    if (TAP(B_B)) { vec v = sk.v; to_air(V(v.x + sk.wall.x * 9, 9.5f, v.z + sk.wall.z * 9)); sk.p = vmad(sk.p, sk.wall, .3f); sk.n = V(0, 1, 0); sk.f = vnorm(V(sk.v.x, 0, sk.v.z)); sk.ev |= EV_POP; return; }
    if (h.n.y > .6f && h.d < .2f) { sk.mode = M_ROLL; sk.n = h.n; sk.p = vmad(sk.p, h.n, -h.d); sk.f = vnorm(V(sk.v.x, 0, sk.v.z)); sk.spd = vlen(sk.v); sk.p = vmad(sk.p, sk.wall, .3f); return; }
    static float jam; jam = vlen(vsub(sk.p, o)) < .3f * vlen(sk.v) * DT || h.n.y >= .5f ? jam + DT : 0; if (h.d > .5f || sk.air_t > 3.5f || jam > .2f) { jam = 0; vec v = sk.v; to_air(V(v.x + sk.wall.x * 2, v.y + 3, v.z + sk.wall.z * 2)); sk.n = V(0, 1, 0); sk.f = vnorm(V(v.x, 0, v.z)); return; }
    if (h.n.y < .5f) sk.p = vmad(sk.p, h.n, .02f - h.d); else sk.p = o;
}

// ---------------------------------------------------------------- the web. Same rules as Nightjar: hold R, it needs a real wall, let go on the way up
#define HAND 2.6f
static void swing_try(void) {
    float s = vlen(V(sk.v.x, 0, sk.v.z)); vec f = s > 4 ? vnorm(V(sk.v.x, 0, sk.v.z)) : V(sinf(cam.yaw), 0, cosf(cam.yaw)), r = V(f.z, 0, -f.x); float turn = pad_x(), best = 1e9f; vec at = {0};
    for (int i = 0; i < n_tower; i++) { const Tower *t = &towers[i]; if (t->h < sk.p.y + 8 || absf(t->x - sk.p.x) > 80 || absf(t->z - sk.p.z) > 80) continue;
        for (int q = 0; q < 2; q++) { float want = minf(t->h - .5f, sk.p.y + 30), R = 18 + q * 14; vec c = vmad(sk.p, f, R); float X = clampf(c.x, t->x - t->hx, t->x + t->hx), Z = clampf(c.z, t->z - t->hz, t->z + t->hz); if (X == c.x && Z == c.z) X = t->x < sk.p.x ? t->x + t->hx : t->x - t->hx;
            vec d = V(X - sk.p.x, 0, Z - sk.p.z); float D = vlen(d), fw = dot(d, f), sd = dot(d, r); if (D > 62 || fw < 5) continue; int sg = sd > 0 ? 1 : -1; float score = absf(fw - 26) + absf(sd) * .35f + absf(want - sk.p.y - 30) * .7f + (sg == sk.side ? 7 : 0) - sg * turn * 16; if (score < best) { best = score; at = V(X, want, Z); } } }
    if (best > 1e8f) {                                                    // over the canal the big bridges will do
        static const float bz[4] = {118, 292, 446, 572}; for (int i = 0; i < 4; i++) { float dz = (bz[i] - sk.p.z) * f.z; if (dz > 6 && dz < 46 && absf(sk.p.x) < 60) { best = 1; at = V(sk.p.x, i == 3 ? 27 : sk.p.y + 16, bz[i]); } } if (best > 1e8f) { sk.again = .25f; return; } }
    float side = dot(vsub(at, sk.p), r); sk.side = side > 0 ? 1 : -1; sk.hold = at; sk.wall = vmad(at, r, -side * .86f); vec d = vsub(sk.wall, V(sk.p.x, sk.p.y + HAND, sk.p.z)); sk.rope = vlen(d); sk.want = clampf(at.y - HAND - 5, 7, minf(sk.rope, 42));
    if (s < 14) { sk.v.x = f.x * 14; sk.v.z = f.z * 14; } sk.mode = M_SWING; sk.line_t = sk.hung = 0; sk.f = f; sk.n = V(0, 1, 0); caught(); sk.vert = false; sk.ev |= EV_WEB; trick("Swing");
}
static void swing_go(void) { float s = vlen(V(sk.v.x, 0, sk.v.z)); bool foot = sk.afoot; vec v = sk.v; sk.f = s > 1 ? vnorm(V(v.x, 0, v.z)) : sk.f; if (v.y > -6) { float k = s > 1 ? minf(1.12f, 60 / s) : 1; v = V(v.x * k, minf(maxf(v.y, 0) * 1.05f + 9, 32), v.z * k); } if (foot) { sk.mode = M_WALK; sk.ground = false; sk.v = v; sk.face = atan2f(sk.f.x, sk.f.z); } else { vec u = vsub(sk.hold, sk.p); to_air(v); u.y = maxf(u.y, 4); sk.n = vnorm(u); sk.f = vnorm(vsub(sk.f, vmul(sk.n, dot(sk.f, sk.n)))); } sk.again = .22f; sk.ev |= EV_LETGO; }
static void swing(void) {
    head_bump(); bool go = !HR; vec from = sk.p;
    if (sk.line_t < 1) { sk.line_t = minf(1, sk.line_t + DT * 6.5f); sk.v.y -= 32 * DT; sk.p = vmad(sk.p, sk.v, DT); if (sk.line_t >= 1) { vec d = vsub(V(sk.p.x, sk.p.y + HAND, sk.p.z), sk.wall); sk.rope = vlen(d) * 1.01f; if (sk.want > sk.rope) sk.want = sk.rope; } }
    else {
        float v = vlen(sk.v), in = pad_x(); vec r = V(sk.f.z, 0, -sk.f.x); sk.v.y -= 40 * DT; if (v < (HU ? 58 : 44)) { float a = v < 26 && !HD ? 34 : HU ? 17 : HD ? -14 : 6; sk.v = vmad(sk.v, sk.f, a * DT); } sk.v = vmad(sk.v, r, in * 26 * DT);
        sk.rope += (sk.want - sk.rope) * minf(1, DT * 3.4f); sk.p = vmad(sk.p, sk.v, DT); vec d = vsub(V(sk.p.x, sk.p.y + HAND, sk.p.z), sk.wall); float D = vlen(d);
        if (D > sk.rope) { vec u = vmul(d, 1 / D); sk.p = vmad(sk.p, u, maxf(sk.rope - D, -.9f)); float o = dot(sk.v, u); if (o > 0) { float was = vlen(sk.v); sk.v = vmad(sk.v, u, -o); float now = vlen(sk.v); if (now > 1) sk.v = vmul(sk.v, minf(1.25f, 1 + (was / now - 1) * .8f)); } }
        sk.hung += DT; float s = vlen(V(sk.v.x, 0, sk.v.z)), ahead = dot(vsub(sk.p, sk.wall), sk.f); if (s > 5) { vec q = V(sk.v.x / s, 0, sk.v.z / s); if (dot(q, sk.f) > 0) sk.f = vnorm(vlerp(sk.f, q, minf(1, DT * 7))); }
        if ((ahead > 0 && (sk.v.y > 0 ? sk.p.y + HAND > sk.hold.y - sk.rope * .6f || s < 9 : s < 9)) || sk.hung > 2.6f) go = true;
    }
    Hit h = world_hit(sk.p); if (h.d < -.8f) { sk.p = from; sk.v = vmul(sk.v, .3f); go = true; h = world_hit(sk.p); }       // the line would have pulled him through a wall
    if (h.d < .5f) { sk.p = vmad(sk.p, h.n, .5f - h.d); float o = dot(sk.v, h.n); if (o < 0) sk.v = vmad(sk.v, h.n, -o); if (h.n.y > .6f && sk.v.y < 1 && sk.hung > .3f && vlen(sk.v) < 14) go = true; }
    if (go) swing_go();
}

// ---------------------------------------------------------------- falling over, and on foot
static void slammed(void) {
    sk.slam_t += DT; sk.v.y -= grav() * DT; sk.p = vmad(sk.p, sk.v, DT); Hit h = world_hit(sk.p); if (h.d < .02f) { sk.p = vmad(sk.p, h.n, -h.d); float o = dot(sk.v, h.n); if (o < 0) sk.v = vmad(sk.v, h.n, -o * 1.25f); sk.v = vmul(sk.v, 1 - 2.6f * DT); sk.n = vnorm(vlerp(sk.n, h.n.y > .3f ? h.n : V(0, 1, 0), .15f)); }
    sk.body_v.y -= grav() * DT; sk.body = vmad(sk.body, sk.body_v, DT); Hit b = world_hit(sk.body); if (b.d < .15f) { sk.body = vmad(sk.body, b.n, .15f - b.d); float o = dot(sk.body_v, b.n); if (o < 0) sk.body_v = vmad(vmul(sk.body_v, .7f), b.n, -o * 1.1f); }
    if (sk.slam_t > 1 && sk.slam_t < SLAM_UP && dn) sk.slam_t = SLAM_UP; if (sk.slam_t >= SLAM_UP) { sk.v = vmul(sk.v, .8f); sk.body_v = V(0, 0, 0); sk.body = vlerp(sk.body, vadd(sk.p, V(0, .05f, 0)), .2f); }
    if (sk.slam_t > SLAM_END) { vec f = V(sk.v.x, 0, sk.v.z); if (dot(f, f) < .5f) f = V(sk.f.x, 0, sk.f.z); if (dot(f, f) < .01f) f = V(0, 0, 1); h = world_hit(sk.p); float X = sk.p.x - cut_x(sk.p.z); if (h.n.y < .7f) sk.p = V(cut_x(sk.p.z) + clampf(X, -9, 9), maxf(sk.p.y, -5.9f), sk.p.z); place(vmad(sk.p, V(0, 1, 0), .02f), f, M_AIR); }
}
static void step_off(void) { sk.fakie = false; line_end(true); sk.mode = M_WALK; sk.v = vmul(sk.f, minf(sk.spd, 7)); sk.v.y = 0; sk.ground = true; sk.face = atan2f(sk.f.x, sk.f.z); sk.n = V(0, 1, 0); sk.man_on = 0; sk.load = 0; sk.climb = 0; sk.p.y += .05f; sk.ev |= EV_STEP; }
static void step_on(void) { sk.fakie = false; float s = vlen(V(sk.v.x, 0, sk.v.z)); sk.f = V(sinf(sk.face), 0, cosf(sk.face)); sk.n = V(0, 1, 0); if (sk.ground) { sk.spd = s; sk.mode = M_ROLL; sk.push_t = 0; sk.rest = s < 1; } else to_air(sk.v); sk.load = 0; sk.still = 0; sk.lean = 0; sk.ev |= EV_LAND; }
static void walk(void) {
    float g = grav() * 1.15f, ix = pad_x(), iz = (HU ? 1 : 0) - (HD ? 1 : 0); bool on_climb = false;
    float a = atan2f(ix, iz) + cam.yaw, run = HA ? 9.5f : 4.6f; if (cheat[C_SPIDER]) run *= 1.6f; vec want = ix || iz ? V(sinf(a) * run, 0, cosf(a) * run) : V(0, 0, 0); float k = minf(1, DT * (sk.ground ? 12 : 3));
    if (ix || iz || sk.ground) { sk.v.x += (want.x - sk.v.x) * k; sk.v.z += (want.z - sk.v.z) * k; } if (ix || iz) sk.face += wrapf(a - sk.face) * minf(1, DT * 12);
    sk.again = maxf(0, sk.again - DT); if (cheat[C_SPIDER] && HR && sk.again <= 0) { if (sk.ground) { sk.v.y = 15; sk.ground = false; sk.again = .18f; sk.ev |= EV_POP; } else { sk.afoot = true; swing_try(); if (sk.mode == M_SWING) return; } }
    if (TAP(B_B) && sk.ground) { sk.v.y = cheat[C_SPIDER] ? 21 : 8.6f; sk.ground = false; sk.ev |= EV_POP; sk.air_t = 0; }
    sk.v.y -= g * DT; if (sk.v.y < -45) sk.v.y = -45; sk.p = vmad(sk.p, sk.v, DT); sk.air_t += DT;
    // body: two balls, at the knee and at the chest
    for (int i = 0; i < 2; i++) { vec c = V(sk.p.x, sk.p.y + (i ? 1.75f : .5f), sk.p.z); Hit h = world_hit(c); float r = .46f; if (h.d >= r) continue; float push = r - h.d;
        if (h.n.y > .64f) { if (!i) { sk.p.y += push / h.n.y; if (sk.v.y < 0) { if (!sk.ground && sk.v.y < -7) sk.ev |= EV_LAND; sk.v.y = 0; } sk.ground = true; sk.air_t = 0; } continue; }
        bool in = want.x * h.n.x + want.z * h.n.z < -.5f;
        if (in && !i) { vec up = V(sk.p.x - h.n.x * .7f, sk.p.y + 1.55f, sk.p.z - h.n.z * .7f); Hit u = world_hit(up); if (u.d > .35f && h.n.y > -.1f) { sk.p.y += minf(.16f, push + .1f); if (sk.v.y < 0) sk.v.y = 0; on_climb = true; sk.ground = true; } }      // small steps are just walked up
        if (in && HB && h.n.y > -.2f) { sk.v.y = 4.2f; on_climb = true; }                                                             // hold B to scramble up anything steep
        sk.p = vmad(sk.p, h.n, push); float o = dot(sk.v, h.n); if (o < 0 && !on_climb) sk.v = vmad(sk.v, h.n, -o); else if (o < 0) { float vy = sk.v.y; sk.v = vmad(sk.v, h.n, -o); sk.v.y = maxf(vy, sk.v.y); }
    }
    if (sk.air_t > .12f && !on_climb) sk.ground = false; float s = vlen(V(sk.v.x, 0, sk.v.z)); if (sk.ground) { float o = sk.foot; sk.foot += s * DT * .36f / (1 + maxf(0, s - 4.6f) * .075f); if ((int)(sk.foot * 2) != (int)(o * 2) && s > 1) sk.ev |= EV_STEP; } sk.spd = s; sk.n = V(0, 1, 0); sk.f = V(sinf(sk.face), 0, cosf(sk.face));
    if (TAP(B_Y)) step_on();
}

// ---------------------------------------------------------------- Loud: every line stands up and becomes a rail
static vec bend(const float (*c)[3], int i, float f) {
    float o[3]; for (int k = 0; k < 3; k++) { float a = c[i - 1][k], b = c[i][k], d = c[i + 1][k], e = c[i + 2][k]; o[k] = .5f * (2 * b + (d - a) * f + (2 * a - 5 * b + 4 * d - e) * f * f + (3 * b - a - 3 * d + e) * f * f * f); }
    return V(o[0], o[1], o[2]);
}
static bool clear_way(vec a, vec b) { int n = 1 + (int)(vlen(vsub(a, b)) * .7f); for (int i = 0; i <= n; i++) { vec m = vlerp(a, b, i / (float)n); world_near(m); if (world_hit(m).d < .4f) return false; } return true; }        // never through a wall
static void sky_rail(vec a, vec b) { if (n_edge < MAX_EDGE && vlen(vsub(a, b)) > .5f) edges[n_edge++] = (Edge){a, b, E_LINE, 255, 1}; }
// the long one down the canal is always the same, so it is worked out before anyone is skating
static vec long_[60][2]; static int n_long;
static void long_line(void) {
    static const float c[13][3] = {{0, -5.5f, 128}, {3, -5.2f, 150}, {4, -3, 172}, {8, 3, 194}, {0, 10, 216}, {-13, 16, 238}, {-15, 20, 260}, {0, 20, 282}, {14, 15, 304}, {17, 9, 326}, {17, 2, 348}, {4, -3, 372}, {0, -5, 396}};
    if (n_long) return; vec o = {0}; for (int i = 1; i < 11; i++) for (int k = 0; k < 6; k++) { vec q = bend(c, i, k / 6.f); if ((i > 1 || k) && clear_way(o, q)) { long_[n_long][0] = o; long_[n_long++][1] = q; } o = q; } world_dirty();
}
// his own lines go up a couple of pieces at a time while the colour spreads: all at once would hold everything up
bool sky_busy; static int up_line, up_at;
static void loud_raise(void) {
    for (int n = 0; n < 2 && sky_busy; n++) {
        const Line *l = &lines[up_line]; int st = l->n > 40 ? 2 : 1; if (l->n < 4 || up_at + st >= l->n) { up_at = 0; if (++up_line >= N_LINE) sky_busy = false; continue; }
        const int16_t *a = l->p[up_at], *b = l->p[up_at += st]; float h = 5 + up_line * 2.5f; vec A = V(a[0] / 32.f, a[1] / 32.f + h, a[2] / 32.f), B = V(b[0] / 32.f, b[1] / 32.f + h, b[2] / 32.f); if (clear_way(A, B)) sky_rail(A, B);
    }
    sky_edges = n_edge - n_edge_fixed; world_dirty();
}
void loud_start(void) {
    if (sk.loud > 0) return;
    n_edge = n_edge_fixed; long_line(); for (int i = 0; i < n_long; i++) sky_rail(long_[i][0], long_[i][1]);
    sky_edge0 = n_edge_fixed; sky_edges = n_edge - n_edge_fixed; sky_busy = true; up_line = up_at = 0; sk.loud = 90; sk.loud_in = 0; sk.found_loud = true; world_dirty(); sk.ev |= EV_PILL;
}
void loud_stop(void) {
    if (sk.loud <= 0) return;
    sk.loud = 0; if (sk.mode == M_GRIND && sk.edge >= n_edge_fixed) to_air(vmul(sk.f, sk.spd)); if (sk.mode == M_WALL) to_air(vmad(sk.v, sk.wall, 2)); sk.n = V(0, 1, 0);
    n_edge = n_edge_fixed; sky_edges = 0; sky_busy = false; world_dirty(); pill_i = (pill_i + 1) % N_PILL; pill_on = true;
}

// ---------------------------------------------------------------- the night guard
static void guard_step(void) {
    static const float way[4][2] = {{40, 154}, {108, 154}, {108, 252}, {40, 252}}; static int at; Guard *g = &guard; bool in = sk.p.x > SQUARE.x0 && sk.p.x < SQUARE.x1 && sk.p.z > SQUARE.z0 && sk.p.z < SQUARE.z1; float to_x = way[at][0], to_z = way[at][1], sp = 2.4f;
    if (g->state == 2) { if ((g->t -= DT) <= 0) { g->state = 0; g->t = 0; } }
    else if (g->state == 0) { g->t = in ? g->t + DT : maxf(0, g->t - DT * 2); if (g->t > 30 && !LOUD) { g->state = 1; g->t = 0; } }
    else { to_x = sk.p.x; to_z = sk.p.z; sp = 3.7f; g->t += DT; if (!in || LOUD) { g->state = 0; g->t = 0; } }
    float dx = to_x - g->p.x, dz = to_z - g->p.z, D = vsqrt(dx * dx + dz * dz);
    if (g->state == 0 && D < 3) at = (at + 1) & 3;
    if (g->state == 1 && D < 2.2f && absf(sk.p.y - g->p.y) < 5 && sk.mode != M_AIR) { line_end(false); place(V(29, 0, 204), V(0, 0, 1), sk.mode == M_WALK ? M_WALK : M_ROLL); cam.p = V(29, 3.2f, 197); g->state = 0; g->t = 0; sk.ev |= EV_OUT; return; }
    g->yaw += wrapf(atan2f(dx, dz) - g->yaw) * .06f; if (D > .5f) { g->p.x += sinf(g->yaw) * sp * DT; g->p.z += cosf(g->yaw) * sp * DT; g->walk += sp * DT * .36f; }
}

// ---------------------------------------------------------------- one step
static void long_line(void);
void sim_init(void) { long_line(); memset(&sk, 0, sizeof sk); sk.mark = V(-21.5f, 0, 100); sk.mark_f = V(0, 0, 1); guard = (Guard){.p = {40, 0, 154}}; place(sk.mark, sk.mark_f, M_ROLL); cam = (Camera){.p = {-19.5f, 2.4f, 95.4f}, .off = -.46f, .back = 5}; }
void sim_mark(void) { go_mark(); }
void sim_step(uint32_t held, uint32_t down) {
    dn = down; PL = held & B_LEFT; PR = held & B_RIGHT; HU = held & B_UP; HD = held & B_DOWN; HA = held & B_A; HB = held & B_B; HX = held & B_X; HL = held & B_L; HR = held & B_R;
    float px = absf(sk.p.x - pill_at[pill_i].x) + absf(sk.p.z - pill_at[pill_i].z);
    if (pill_on && !LOUD && sk.mode != M_SLAM && px < 1.9f && absf(sk.p.y - pill_at[pill_i].y) < 2.6f) { pill_on = false; loud_start(); }      // through it is into it. Nothing stops for a question
    if (cheat[C_LOUD]) { if (!LOUD) loud_start(); sk.loud = 90; } else if (LOUD) { sk.loud -= DT; if (sk.loud <= 0) { sk.loud = .001f; loud_stop(); } }
    sk.loud_in = clampf(sk.loud_in + (LOUD ? DT * .8f : -DT * .8f), 0, 1); sk.last_t = maxf(0, sk.last_t - DT); sk.land_t = maxf(0, sk.land_t - DT * 3);
    // Select: tap to go back to the marker, hold to set it
    static float sel; if (held & B_SELECT) { sel += DT; if (sel > .45f && sel < 9 && (sk.mode == M_ROLL || sk.mode == M_WALK) && sk.n.y > .8f) { sk.mark = sk.p; sk.mark_f = sk.f; sk.has_mark = true; sk.ev |= EV_CATCH; sel = 10; } } else { if (sel > 0 && sel < .45f) go_mark(); sel = 0; }
    if (sky_busy) loud_raise();
    world_near(sk.p); world_float = ride == R_BATH;
    if (((TAP(B_Y) && sk.spd < 2.5f) || (HL && HR && TAP(B_L | B_R))) && sk.mode == M_ROLL && !HB && sk.n.y > .7f) { step_off(); dn &= ~(B_Y | B_L | B_R); }
    switch (sk.mode) { case M_ROLL: roll(); break; case M_AIR: air(); break; case M_GRIND: grind(); break; case M_SLAM: slammed(); break; case M_WALK: walk(); break; case M_SWING: swing(); break; case M_WALL: wall(); break; }
    { vec q = sk.p; sk.p.x = clampf(q.x, -189.5f, 189.5f); sk.p.z = clampf(q.z, -33.8f, WORLD_LEN - 8.3f); if (sk.p.x != q.x) sk.v.x = 0; if (sk.p.z < PIPE_END && sk.p.x * sk.p.x + (sk.p.y + CUT_R - PIPE_R) * (sk.p.y + CUT_R - PIPE_R) > (PIPE_R + .4f) * (PIPE_R + .4f)) sk.p.z = PIPE_END + .3f; if (sk.p.z != q.z) sk.v.z = 0; if (sk.mode == M_SWING && (sk.p.x != q.x || sk.p.z != q.z)) { swing_go(); sk.v.x = sk.p.x != q.x ? q.x < 0 ? 8 : -8 : sk.v.x; sk.v.z = sk.p.z != q.z ? q.z < 300 ? 8 : -8 : sk.v.z; } }      // the edge of the map
    { float s = vlen(sk.v); if (s > 60) sk.v = vmul(sk.v, 60 / s); }                       // slow enough that nothing is ever passed through
    if (sk.in_line) line_point();
    float X = sk.p.x - cut_x(sk.p.z);
    if (absf(X) < 17 && flooded(sk.p.z) && sk.p.y < WATER_Y - (ride == R_BATH && sk.mode != M_WALK ? 1.5f : .5f) && sk.p.z > PIPE_END) { line_end(false); sk.ev |= EV_SPLASH; float s = X < 0 ? -1 : 1; place(V(cut_x(sk.p.z) + s * 18.4f, .02f, sk.p.z), V(0, 0, 1), sk.mode == M_WALK ? M_WALK : M_ROLL); }
    if (sk.p.y < -9 || sk.p.y > 300 || !(sk.p.x > -400 && sk.p.x < 400)) go_mark();                                                       // never leave anyone outside the world
    // valves: walk up, then roll L to R
    sk.valve = 0; if (sk.mode == M_WALK) for (int i = 0; i < N_VALVE; i++) { vec d = vsub(sk.p, valve_at[i]); if (valve_open[i] || dot(d, d) > 12) continue; sk.valve = i + 1; static int last; int t = TAP(B_L) ? 1 : TAP(B_R) ? 2 : 0; if (t && t != last) { last = t; sk.valve_u += .1f; sk.ev |= EV_CATCH; if (sk.valve_u >= 1) { valve_open[i] = 1; sk.valve_u = 0; sk.ev |= EV_VALVE; } } }
    if (!sk.valve) sk.valve_u = 0;
    guard_step();
}

// ---------------------------------------------------------------- the camera: low, behind, and slow to panic
void cam_step(void) {
    float big = cheat[C_GIANT] ? 2.1f : 1; bool foot = sk.mode == M_WALK, web = sk.mode == M_SWING; vec v = sk.mode == M_ROLL || sk.mode == M_GRIND ? vmul(sk.f, sk.spd) : sk.v; float s = vsqrt(v.x * v.x + v.z * v.z);
    if (s > .8f && sk.mode != M_SLAM) { float d = wrapf(atan2f(v.x, v.z) - cam.yaw), rate = minf(3.6f, .5f + s * .4f); if (absf(d) > 2.1f) rate = sk.n.y < .95f || sk.vert ? .35f : foot ? 0 : 1.5f; else if (sk.vert) rate *= .5f; if (foot) rate *= .5f; cam.yaw = wrapf(cam.yaw + d * minf(1, rate * DT)); }
    if (foot && !sk.valve) cam.yaw += ((HR && !cheat[C_SPIDER] ? 1 : 0) - (HL ? 1 : 0)) * 2.2f * DT;
    // a little to one side, so you can see the board and what his feet do to it. Round further and closer for a trick
    bool act = sk.mode == M_AIR && (sk.grab || sk.kicks || sk.shoves || absf(sk.spin_v) > 2); float side = sk.goofy ? 1 : -1, off = foot || web || sk.mode == M_WALL ? 0 : sk.n.y < .8f ? .2f : act ? 1.0f : sk.mode == M_AIR || sk.mode == M_GRIND ? .8f : HB ? .7f : .46f, back = web ? 5.4f : foot ? 5.4f : act ? 4.4f : 4.8f + minf(1.1f, s * .05f); if (LOUD) back += .9f; if (sk.vert) back = 6.4f; if (sk.mode == M_WALL) back = 3;
    cam.off += (off * side - cam.off) * minf(1, DT * 6); cam.back += (back * big - cam.back) * minf(1, DT * 4.5f);
    // free_: where it would like to be. cam.p: the same, but never on the far side of a wall
    bool fresh_ = false; static vec free_, out_, body_; static float clear_ = 1, lift; if (cam.p.x != out_.x || cam.p.y != out_.y || cam.p.z != out_.z) { free_ = cam.p; clear_ = 1; fresh_ = true; }
    float up = (web ? .9f : 2.35f) * big, a = cam.yaw + cam.off; float bk = cam.back * (1 - lift * .13f); vec to = V(sk.p.x - sinf(a) * bk, sk.p.y + up + lift, sk.p.z - cosf(a) * bk); if (sk.mode == M_WALL) to = vmad(to, sk.wall, 8);                    // stand off the wall, clear of signs and awnings
    if (sk.vert && sk.p.y > sk.lip) to.y = sk.lip + 1.4f + (sk.p.y - sk.lip) * .55f;
    // move with him, and only ease the difference: he never slides about the screen
    static vec old; vec mv = vsub(sk.p, old); old = sk.p; if (dot(mv, mv) > 9) { mv = V(0, 0, 0); fresh_ = true; if (vlen(vsub(free_, sk.p)) > 14) free_ = to; } free_.x += mv.x * .8f; free_.z += mv.z * .8f; free_.y += mv.y * .35f;
    free_.x += (to.x - free_.x) * minf(1, DT * 9); free_.z += (to.z - free_.z) * minf(1, DT * 9); free_.y += (to.y - free_.y) * minf(1, DT * 6);
    Hit h = world_hit(free_); if (h.shape < 0 && h.d < .8f && vlen(vsub(free_, sk.p)) < 26) free_ = vmad(free_, h.n, .8f - h.d); else if (h.shape >= 0 && absf(h.n.y) < .3f && h.d < .7f && h.d > -4) free_ = vmad(free_, h.n, .7f - h.d);      // slide along buildings
    // feel along the line from his chest to the camera, and stop short of anything solid
    body_ = vlerp(body_, foot || web ? V(0, 1, 0) : sk.n, .16f); vec chest = vmad(sk.p, body_, 1.3f * big); { float y = minf(world_roof(chest), chest.y < free_.y + 4 ? world_roof(V(free_.x, chest.y, free_.z)) : 1e6f) - .5f; if (free_.y > y) free_.y = y; }      /* duck under bridges */ vec way = vsub(free_, chest); float L = maxf(vlen(way), .01f), k = 0, want = 1; bool bank = false; way = vmul(way, 1 / L);
    for (int i = 0; i < 9 && k < L; i++) { Hit q = world_hit(vmad(chest, way, k)); float r = minf(.35f, k * .12f); if (q.d < r && k > .6f) { if (q.shape == -1) bank = true; else { want = k / L; float in = -dot(vsub(free_, chest), q.n); if (absf(q.n.y) < .3f && in > 0) free_ = vmad(free_, q.n, minf(in * .35f, .5f)); break; }      /* swing round the corner after him */ } k += maxf(q.d - r * .5f, .3f); }
    lift = clampf(lift + (bank ? 13 : -4) * DT, 0, 4.2f);                 // the lip of the canal is in the way: look over it
    // no room behind him: go up instead, and look down over his shoulder
    { static float boom; float room = want * L, need = 3.6f * big; boom += ((want < 1 && room < need ? vsqrt(need * need - room * room) : 0) - boom) * .24f; if (boom > .05f) { vec e = vadd(vmad(chest, way, minf(room, L)), V(0, boom, 0)); float y = world_roof(chest) - .5f; if (e.y > y) e.y = maxf(y, chest.y); way = vsub(e, chest); L = maxf(vlen(way), .01f); way = vmul(way, 1 / L); clear_ = want = 1; for (k = .6f; k < L;) { Hit q = world_hit(vmad(chest, way, k)); if (q.d < .12f) { want = k / L; break; } k += maxf(q.d, .3f); } } }
    want = maxf(want, minf(1, .9f / L)); clear_ += (want - clear_) * (want < clear_ ? .4f : .07f); cam.p = vmad(chest, way, L * clear_); if (want < clear_ && world_hit(cam.p).d < .3f) { clear_ = want; cam.p = vmad(chest, way, L * clear_); } { Hit q = world_hit(cam.p); if (q.d < .2f && q.d > -2) cam.p = vmad(cam.p, q.n, .2f - q.d); }
    // it never snaps from one place to another, unless the way there is through something
    { static vec was; if (!fresh_) { vec g = vsub(vsub(cam.p, was), mv); float l = vlen(g), most = .5f; if (l > most) { vec p = vmad(vadd(was, mv), g, most / l); bool ok = world_hit(p).d > .15f; for (int i = 1; ok && i < 4; i++) ok = world_hit(vlerp(chest, p, i * .25f)).d > 0; if (ok) cam.p = p; } } was = cam.p; } out_ = cam.p;
    float ah = foot ? 1 : .8f; vec d = V(chest.x + sinf(cam.yaw) * ah - cam.p.x, chest.y + .15f * big - cam.p.y, chest.z + cosf(cam.yaw) * ah - cam.p.z); float yaw = atan2f(d.x, d.z), pitch = atan2f(d.y, vsqrt(d.x * d.x + d.z * d.z)); static float lookp; lookp += (clampf(pitch * .85f, -1.1f, .6f) - lookp) * minf(1, DT * 9); cam.pitch = lookp; if (sk.mode == M_SLAM && sk.slam_t < .3f) cam.pitch += sinf(sk.slam_t * 75) * .035f * (1 - sk.slam_t / .3f); cam.roll += (-sk.lean * .035f - cam.roll) * .1f; cam.look = yaw;
}
