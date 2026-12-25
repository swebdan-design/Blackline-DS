// The skater, what he rides, and everything in the street that moves or changes.
#include "gfx.h"
#include "nj.h"
#include <string.h>
// ---------------------------------------------------------------- the body. Lengths in body heights: x the way his chest faces on a board, y up, z along the board.
// Only hips, neck, head, hands and feet are ever placed. Knees and elbows are worked out, so arms and legs never stretch.
typedef struct { vec hip, neck, head, foot[2], hand[2]; float tw, toe[2]; } Rig;      // tw: how far the chest has turned from x towards z. toe: the same for each foot
#define LEG .25f
#define ARM .165f
#define DECK .068f                                                      // how far the grip is above the ground
static Rig rig;
static void ease_to(vec *a, vec b, float k) { *a = vlerp(*a, b, k); }
static vec chestdir(float tw) { return V(cosf(tw), 0, sinf(tw)); }
FAST static vec joint(vec a, vec c, float len, vec pole) {                      // the knee or elbow between a and c
    vec d = vsub(c, a); float l2 = dot(d, d), h2 = len * len - l2 * .25f; vec m = vmad(a, d, .5f); if (h2 <= 0 || l2 < 1e-5f) return m; pole = vmad(pole, d, -dot(pole, d) / l2); return vmad(m, vnorm(pole), vsqrt(h2));
}
static float key(const float (*k)[4], int n, float u, int c) { int i = 0; while (i < n - 2 && u > k[i + 1][0]) i++; float q = clampf((u - k[i][0]) / (k[i + 1][0] - k[i][0]), 0, 1); return k[i][c] + (k[i + 1][c] - k[i][c]) * q; }
// facing forwards: walking, sitting, hanging, falling
static void facing(Rig *g, float hy, float hz, float lean, float hd) { g->tw = PI / 2; g->toe[0] = g->toe[1] = PI / 2; g->hip = V(0, hy, hz); g->neck = V(0, hy + .3f * cosf(lean), hz + .3f * sinf(lean)); g->head = vadd(g->neck, V(0, .105f, .02f + .06f * sinf(lean) + hd)); }
// ---------------------------------------------------------------- models, built once from the same calls as the city, at 8 times size
static Model limb_, flare_, shoe_, board_, thigh_, shin_, hips_, torso_, arm_, fore_, hand_, head_, rides_[N_RIDE], wheel_, plank_, barrier_, cone_, pill_, post_;
static void mbox(float x, float y, float z, float hx, float hy, float hz, Mat s, Mat t) { m_box(x * 8, z * 8, hx * 8, hz * 8, (y - hy) * 8, (y + hy) * 8, s, t); m_quad(V((x - hx) * 8, (y - hy) * 8, (z - hz) * 8), V((x + hx) * 8, (y - hy) * 8, (z - hz) * 8), V((x + hx) * 8, (y - hy) * 8, (z + hz) * 8), V((x - hx) * 8, (y - hy) * 8, (z + hz) * 8), V(0, -1, 0), s); }
static void mbar(float ax, float ay, float az, float bx, float by, float bz, float r, Mat m) { vec a = V(ax * 8, ay * 8, az * 8), b = V(bx * 8, by * 8, bz * 8); m_bar(a, b, r * 8, m); m_bar(b, a, r * 8, m); }
static void wheels(float w, float l, float r) { Mat p = mat(31, 0x33FF, 58); for (int s = -1; s <= 1; s += 2) for (int e = -1; e <= 1; e += 2) mbox(s * w, r, e * l, r * .5f, r, r, p, p); }
void skater_models(void) {
    for (int q = 0; q < 2; q++) { model_begin(); enum { N = 6 }; float c[N + 1], s[N + 1], K = q ? 1.22f : .86f; for (int i = 0; i <= N; i++) { c[i] = cosf(i * 2 * PI / N) * 8; s[i] = sinf(i * 2 * PI / N) * 8; } for (int i = 0; i < N; i++) m_quad(V(c[i], 0, s[i]), V(c[i + 1], 0, s[i + 1]), V(c[i + 1] * K, 8, s[i + 1] * K), V(c[i] * K, 8, s[i] * K), V(c[i] + c[i + 1], 0, s[i] + s[i + 1]), mat(0, 0, 0)); for (int e = 0; e < 2; e++) { float k = e ? K : 1, y = e ? 8 : 0; vec o = V(0, e ? 1 : -1, 0); m_quad(V(c[0] * k, y, s[0] * k), V(c[1] * k, y, s[1] * k), V(c[2] * k, y, s[2] * k), V(c[3] * k, y, s[3] * k), o, mat(0, 0, 0)); m_quad(V(c[3] * k, y, s[3] * k), V(c[4] * k, y, s[4] * k), V(c[5] * k, y, s[5] * k), V(c[0] * k, y, s[0] * k), o, mat(0, 0, 0)); } *(q ? &flare_ : &limb_) = model_raw(); }
    // made in Blender: see tools/models.py
#define MADE(to, name, N, how) model_begin(); m_model(name, N, V(0, 0, 0), 8, 0); to = how()
    MADE(shoe_, m_shoe, N_SHOE, model_end); MADE(board_, m_board, N_BOARD, model_end); MADE(thigh_, m_thigh, N_THIGH, model_raw); MADE(shin_, m_shin, N_SHIN, model_raw); MADE(hips_, m_hips, N_HIPS, model_raw); MADE(torso_, m_torso, N_TORSO, model_raw); MADE(arm_, m_arm, N_ARM, model_raw); MADE(fore_, m_fore, N_FORE, model_raw); MADE(hand_, m_hand, N_HAND, model_raw); MADE(head_, m_head, N_HEAD, model_raw);
    // shopping trolley
    model_begin(); { Mat w = mat(28, 0x7FFF, 56), k = mat(2, 0x4C1F, 53); wheels(.45f, .7f, .13f); mbox(0, .42f, 0, .5f, .04f, .85f, k, k); for (int s = -1; s <= 1; s += 2) { for (int j = 0; j < 4; j++) mbar(s * .6f, .6f + j * .28f, -.95f, s * .6f, .6f + j * .28f, 1.05f, .035f, w); for (int j = 0; j < 4; j++) mbar(s * .6f, .45f, -.9f + j * .63f, s * .6f, 1.45f, -.95f + j * .66f, .035f, w); } for (int j = 0; j < 4; j++) { mbar(-.6f, .6f + j * .28f, 1.05f, .6f, .6f + j * .28f, 1.05f, .035f, w); mbar(-.6f, .6f + j * .28f, -.95f, .6f, .6f + j * .28f, -.95f, .035f, w); } mbar(-.62f, 1.6f, -1.15f, .62f, 1.6f, -1.15f, .07f, mat(31, 0x2A7F, 57)); } rides_[R_TROLLEY] = model_end();
    // office chair
    model_begin(); { Mat d = mat(1, 0x4C1F, 52), p = mat(28, 0x33FF, 57); for (int i = 0; i < 5; i++) { float a = i * 2 * PI / 5; mbar(0, .25f, 0, sinf(a) * .6f, .16f, cosf(a) * .6f, .05f, p); mbox(sinf(a) * .6f, .08f, cosf(a) * .6f, .08f, .08f, .08f, d, d); } mbar(0, .2f, 0, 0, .8f, .01f, .08f, p); mbox(0, .88f, 0, .5f, .1f, .5f, d, mat(5, 0x4C1F, 53)); mbox(0, 1.7f, -.52f, .46f, .55f, .08f, d, p); for (int s = -1; s <= 1; s += 2) mbar(s * .56f, 1.25f, -.4f, s * .56f, 1.25f, .35f, .06f, p); } rides_[R_CHAIR] = model_end();
    // bathtub, on four small wheels
    model_begin(); { Mat o = mat(29, 0x7FFF, 56), in = mat(20, 0x7F0B, 57), g = mat(31, 0x33FF, 58); wheels(.5f, .9f, .14f); for (int s = -1; s <= 1; s += 2) { mbox(s * .72f, .72f, 0, .07f, .42f, 1.4f, o, g); mbox(0, .72f, s * 1.36f, .72f, .42f, .07f, o, g); } mbox(0, .36f, 0, .7f, .06f, 1.36f, o, in); mbar(-.2f, 1.1f, 1.3f, -.2f, 1.5f, 1.25f, .06f, g); mbar(.2f, 1.1f, 1.3f, .2f, 1.5f, 1.25f, .06f, g); mbox(0, .95f, -.3f, .64f, .02f, 1, mat(26, 0x7F8F, 60), mat(26, 0x7F8F, 60)); mbox(.45f, 1.08f, .3f, .1f, .12f, .14f, mat(31, 0x03FF, 61), mat(31, 0x03FF, 61)); } rides_[R_BATH] = model_end();
    // sofa
    model_begin(); { Mat d = mat(5, 0x5C1F, 52), t = mat(12, 0x6D3F, 53), p = mat(30, 0x33FF, 57); wheels(.95f, .4f, .12f); mbox(0, .5f, .05f, 1.3f, .22f, .55f, d, t); mbox(0, 1.02f, -.5f, 1.3f, .55f, .16f, d, t); for (int s = -1; s <= 1; s += 2) { mbox(s * 1.3f, .72f, 0, .18f, .42f, .62f, d, t); mbox(s * .62f, .78f, .1f, .55f, .1f, .46f, p, p); } } rides_[R_SOFA] = model_end();
    model_begin(); { Mat w = mat(31, 0x2A7F, 56); for (int i = 0; i < 10; i++) { float a = i * PI / 5, b = a + PI / 5; mbar(cosf(a), sinf(a), 0, cosf(b), sinf(b), 0, .09f, w); } for (int i = 0; i < 3; i++) { float a = i * PI / 3; mbar(cosf(a), sinf(a), 0, -cosf(a), -sinf(a), 0, .06f, w); } } wheel_ = model_end();
    model_begin(); { Mat m = mat(1, 0x3C46, 28); mbox(0, .9f, 0, .3f, .9f, .3f, m, m); } post_ = model_end();
    model_begin(); { Mat e = mat(31, 0x43FF, 46), s = mat(2, 0x318C, 12); m_quad(V(-10.4f, 0, -20), V(10.4f, 0, -20), V(10.4f, 13.6f, 20), V(-10.4f, 13.6f, 20), V(0, 1, 0), mat(24, 0x2E9F, 41)); for (int k = -1; k <= 1; k += 2) { m_quad(V(k * 10.4f, 0, -20), V(k * 10.4f, 13.6f, 20), V(k * 10.4f, 0, 20), V(k * 10.4f, 0, 20), V(k, 0, 0), s); mbar(k * 1.3f, 0, -2.5f, k * 1.3f, 1.7f, 2.5f, .06f, e); } mbox(0, .8f, 2.6f, 1.2f, .8f, .1f, s, s); } plank_ = model_end();
    model_begin(); { Mat a = mat(31, 0x7FFF, 57), b = mat(1, 0x2A5F, 53); for (int i = 0; i < 8; i++) mbox(0, .85f, -2.63f + i * .75f, .08f, .32f, .375f, i & 1 ? a : b, i & 1 ? a : b); mbar(0, 1.25f, -3, 0, 1.25f, 3, .1f, mat(31, 0x43FF, 46)); for (int s = -1; s <= 1; s += 2) { mbar(-.4f, 0, s * 2.4f, 0, 1.1f, s * 2.4f, .06f, b); mbar(.4f, 0, s * 2.4f, 0, 1.1f, s * 2.4f, .06f, b); } } barrier_ = model_end();
    model_begin(); { Mat a = mat(31, 0x7FFF, 57), b = mat(2, 0x1A5F, 53); mbox(0, .05f, 0, .38f, .05f, .38f, b, b); mbox(0, .3f, 0, .22f, .2f, .22f, b, b); mbox(0, .62f, 0, .16f, .14f, .16f, a, a); mbox(0, .92f, 0, .09f, .18f, .09f, b, b); } cone_ = model_end();
    model_begin(); { Mat a = mat(31, 0x03FF, 61), b = mat(3, 0x451F, 52); enum { P = 8 }; static const float R[6] = {.09f, .19f, .22f, .22f, .19f, .09f}, Zs[6] = {-.46f, -.38f, -.22f, .22f, .38f, .46f}; for (int j = 0; j < 7; j++) { float r0 = j ? R[j - 1] : 0, r1 = j < 6 ? R[j] : 0, z0 = j ? Zs[j - 1] : -.46f, z1 = j < 6 ? Zs[j] : .46f; for (int h = 0; h < (j == 3 ? 2 : 1); h++) { float A = j == 3 && h ? 0 : z0, B = j == 3 && !h ? 0 : z1; for (int i = 0; i < P; i++) { float p = i * 2 * PI / P, q = p + 2 * PI / P; vec n = V(cosf(p + PI / P), sinf(p + PI / P), j < 1 ? -3 : j > 5 ? 3 : 0); m_quad(V(cosf(p) * r0 * 8, sinf(p) * r0 * 8, A * 8), V(cosf(q) * r0 * 8, sinf(q) * r0 * 8, A * 8), V(cosf(q) * r1 * 8, sinf(q) * r1 * 8, B * 8), V(cosf(p) * r1 * 8, sinf(p) * r1 * 8, B * 8), n, B > 0 && A >= 0 ? a : b); } } } } pill_ = model_end();
}

// ---------------------------------------------------------------- the skater
static vec O, R_, N_, F_; static float HT = 2.75f, flat_ = 1;
static vec J(vec q) { return vadd(vadd(vmad(O, R_, q.x * HT * flat_), vmul(N_, q.y * HT)), vmul(F_, q.z * HT)); }
static vec Jd(vec q) { return vadd(vadd(vmul(R_, q.x), vmul(N_, q.y)), vmul(F_, q.z)); }
// one part of him from a to b. wide: radius across, along 'across'. deep: the other way
FAST static void part(Model m, vec a, vec b, vec across, float wide, float deep, int ink, uint16_t loud, int id) {
    wide *= HT; deep *= HT; vec y = vsub(b, a); vec x = vmad(across, y, -dot(across, y) / maxf(dot(y, y), 1e-5f)); x = vnorm(x); vec z = vnorm(cross(x, y));
    if (flat_ < 1) { x = vmad(x, R_, -dot(x, R_) * .9f); z = vmad(z, R_, -dot(z, R_) * .9f); }
    at_basis(a, vmul(x, wide), y, vmul(z, deep), .125f); pen(ink, loud, id, 1); draw_model(m);
}
// his scarf: a short chain that trails after him, blown back by his own speed
static float wind_dt;
static void scarf(vec at) {
    enum { N = 6 }; static vec p[N], o[N]; static bool on; float L = .2f * HT / 2.75f; vec d = vsub(at, p[0]); if (!on || dot(d, d) > 9) { on = true; for (int i = 0; i < N; i++) p[i] = o[i] = vadd(at, V(0, -L * i, 0)); }
    p[0] = at; float dt = minf(wind_dt, 1 / 30.f), g = dt * dt; static float t; t += dt; if (dt > 0) for (int i = 1; i < N; i++) { vec v = vmul(vsub(p[i], o[i]), .93f); o[i] = p[i]; vec w = vmul(sk.v, -.5f); w.y = -9 + minf(6, sk.spd * .4f) + sinf(t * 11 - i * 1.3f) * sk.spd * .9f; p[i] = vadd(vadd(p[i], v), vmul(w, g)); }
    for (int k = 0; k < 2; k++) for (int i = 1; i < N; i++) { vec q = vsub(p[i], p[i - 1]); float l = vlen(q); if (l > .001f) p[i] = vmad(p[i - 1], q, L / l); float top = at.y + .1f * L * i; if (p[i].y > top) { p[i].y = o[i].y = top; } }
    at_world(at); pen(31, 0x03FF, 58, 3); for (int i = 1; i < N; i++) strip(p[i - 1], p[i], (.1f + i * .012f) * HT / 2.75f);
}
static int way(float yaw, int n) { return (int)((yaw - cam.look) * n / (2 * PI) + n * 100 + .5f) & (n - 1); }
// all black, with a pale edge, like the pilot in Nightjar
FAST static void person3(const Rig *g, const uint16_t c[4]) {                 // c: top, trousers, shoes, hat
    float hd = cheat[C_HEAD] ? 2.2f : 1.2f, ht = g->tw * .5f + (g->tw > 1.4f ? PI / 4 : 0);
    vec cd = chestdir(g->tw), ax = V(-cd.z, 0, cd.x), hc = chestdir(ht), hx = V(-hc.z, 0, hc.x), AX = Jd(ax), CD = Jd(cd), HX = Jd(hx); vec top = g->neck, up = vnorm(vsub(g->neck, g->hip));
    for (int i = 0; i < 2; i++) {
        float s = i ? -1 : 1; vec h = vmad(g->hip, hx, s * .048f), f = g->foot[i], d = vsub(f, h); float l = vlen(d); if (l > LEG * 1.985f) f = vmad(h, d, LEG * 1.985f / l);       // never longer than the leg
        vec k = joint(h, f, LEG, vadd(vmad(hc, hx, s * .32f), V(0, .1f, 0))), K = J(k), A = J(f); part(thigh_, J(h), vmad(K, vsub(K, J(h)), .05f), HX, .098f, .098f, 0, c[1], 49 + 2 * i); part(shin_, vmad(K, vsub(A, K), -.06f), vlerp(K, A, .97f), HX, .096f, .096f, 0, c[1], 49 + 2 * i);
        vec t = Jd(chestdir(g->toe[i])), n = vnorm(vmad(vsub(K, A), t, -dot(vsub(K, A), t))); if (g->foot[i].y < DECK + .06f || sk.mode != M_WALK) n = N_; float ss = HT / 2.75f * .125f; at_basis(vmad(A, n, -.045f * HT + .105f * HT / 2.75f), vnorm(cross(n, t)), n, t, ss); draw_model(shoe_);
        vec sh = vmad(vmad(top, ax, s * .078f), up, -.045f), w = g->hand[i]; d = vsub(w, sh); l = vlen(d); if (l > ARM * 1.98f) w = vmad(sh, d, ARM * 1.98f / l); vec e = joint(sh, w, ARM, vadd(vmad(vmul(cd, -.8f), ax, s * .5f), V(0, -.55f, 0))), S = J(sh), E = J(e), W = J(w); part(arm_, S, E, CD, .086f, .086f, 0, c[0], 48 + 4 * i); part(fore_, vmad(E, vsub(E, S), .04f), W, CD, .086f, .086f, 0, c[0], 48 + 4 * i); vec o = vsub(W, E); part(hand_, W, vmad(W, o, .36f), vmul(AX, s), .08f, .08f, 31, 0x3239, 60);
    }
    vec H = J(g->hip), T = J(top), U = vnorm(vsub(T, H)); part(hips_, vmad(H, U, -.05f * HT), vmad(H, U, .07f * HT), HX, .1f, .1f, 0, c[1], 50); part(torso_, vmad(H, U, .02f * HT), T, AX, .088f, .096f, 0, c[0], 50);
    // head: it looks where he is going
    vec q = J(g->head), u = vnorm(vadd(vsub(q, T), N_)), look = sk.mode == M_WALK || sk.mode == M_SWING || ride != R_BOARD ? CD : vnorm(vadd(vmul(CD, .45f), vmul(vnorm(sk.mode == M_SLAM ? CD : sk.v.x * sk.v.x + sk.v.z * sk.v.z > 1 && sk.mode == M_AIR ? sk.v : sk.f), 1))), lx = vnorm(cross(u, look)); look = cross(lx, u); float h = HT * hd;
    part(limb_, vmad(T, U, -.02f), q, AX, .046f, .046f, 31, 0x7FFF, 58); at_basis(vmad(q, u, .012f * h), vmul(lx, .1f * h), vmul(u, .1f * h), vmul(look, .1f * h), .125f); pen(0, c[3], 53, 1); draw_model(head_);
    scarf(vmad(vmad(T, U, .012f * HT), CD, -.04f * HT));
}
FAST static void shadow(vec p, vec along, float w, float l) {                  // soft, and the shape of what makes it
    Hit h = world_hit(p); if (h.d > 12 || h.n.y < -.3f) return; vec c = vmad(p, h.n, -h.d + .04f), b = vnorm(vsub(along, vmul(h.n, dot(along, h.n)))), a = cross(h.n, b); float k = 1 - minf(.45f, h.d * .06f); w *= k; l *= k; at_world(c); pen(0, 0x2C09, 3, 2 | (h.d > 3 ? 16 : 22) << 8);
    static const float C[8] = {1, .7071f, 0, -.7071f, -1, -.7071f, 0, .7071f}; vec q[8]; for (int i = 0; i < 8; i++) q[i] = vmad(vmad(c, a, C[(i + 6) & 7] * w), b, C[i] * l); quad(q[0], q[1], q[2], q[3]); quad(q[4], q[5], q[6], q[7]); quad(q[0], q[3], q[4], q[7]);
}
// where he is in a push. Time, then the pushing foot: out, up, along
static const float PUSH[8][4] = {{0, 0, .108f, -.165f}, {.11f, .1f, .165f, .03f}, {PUSH_ON, .13f, .045f, .2f}, {(PUSH_ON + PUSH_OFF) / 2, .13f, .045f, .0f}, {PUSH_OFF, .125f, .05f, -.2f}, {.6f, .12f, .14f, -.29f}, {.84f, .1f, .165f, .03f}, {1, 0, .108f, -.165f}};
static void web_line(vec h) { vec b = vlerp(h, sk.hold, sk.line_t), o = h; at_world(h); pen(31, 0x7FFF, 45, 3); for (int i = 1; i <= 8; i++) { float u = i / 8.f; vec q = vlerp(h, b, u); q.y -= sinf(u * PI) * (1 - sk.line_t) * 3; strip(o, q, .075f); o = q; } }      // with a little belly while it is on its way
void skater_draw(float t) {
    static float last, airy; static int was_mode; float dt = clampf(t - last, 0, .1f); last = t; wind_dt = dt; bool on = ride == R_BOARD, walk = sk.mode == M_WALK, web = sk.mode == M_SWING, hang = web, loud = sk.loud > 0; float S = cheat[C_GIANT] ? 2 : 1; HT = 2.75f * S; flat_ = cheat[C_PAPER] ? .1f : 1;
    // on the web he is the same skater, board and all, hanging from one hand: turned with the line, about his middle
    static vec slip, wup; if (hang) { vec d = vnorm(vsub(sk.hold, vadd(sk.p, V(0, 1.45f * S, 0)))); if (d.y < .35f) d = vnorm(V(d.x, .4f, d.z)); d = vnorm(V(d.x, d.y + 1.3f, d.z));      /* he leans with the web, but never so far that only his shoes are seen */
        if (was_mode != M_SWING) wup = sk.n; wup = vnorm(vlerp(wup, d, minf(1, dt * 9))); }
    ease_to(&slip, hang ? vsub(V(0, 1.45f * S, 0), vmul(wup, 1.45f * S)) : V(0, 0, 0), minf(1, dt * (hang ? 14 : 9))); if (!hang && sk.mode != M_AIR) slip = V(0, 0, 0); vec base = vadd(sk.p, slip);
    vec n = hang ? wup : sk.n, f = sk.f, r = vnorm(cross(n, f)); f = cross(r, n); Rig g; bool turned = sk.fakie != sk.goofy && !walk && !(web && sk.afoot); float go = turned ? -1 : 1; int bk = turned ? 0 : 1, fr = !bk;       // go: which way along the board he is travelling. bk: the foot at the back
    float kb = minf(1, dt * 14), kh = minf(1, dt * 12), kf = minf(1, dt * 26); static const uint16_t c[4] = {0x451F, 0x03FF, 0x7FFF, 0x7E0A};
    // ---- the board: height, nose up, roll, turned flat
    float by = 0, pitch = 0, roll = 0, yaw = 0; bool flip = sk.kicks || sk.shoves; float fu = flip ? 1 - clampf(sk.flip_t / .4f, 0, 1) : 0;
    if (sk.mode == M_AIR && on) { float a = sk.air_t; airy = a; if (!sk.vert && !sk.grab) { float p = a < .07f ? a / .07f : clampf(1 - (a - .07f) / .17f, 0, 1); pitch = p * .72f * go * (flip ? .5f : 1); if (sk.v.y < -3) pitch -= .1f * go; } by = ease(a * 4) * .05f; }
    if (sk.man_on) pitch = (sk.man_on * .33f + sk.man * .12f) * go; if (sk.mode == M_ROLL && sk.kick > .02f) pitch += sk.kick * .22f * go;
    if (sk.mode == M_GRIND) pitch = (sk.gkind == 1 ? -.27f : sk.gkind == 2 || sk.gkind == 4 ? (sk.gkind == 4 ? -.16f : .27f) : 0) * go;
    if (sk.grab) { by += .17f; pitch += (sk.grab == 3 ? .42f : sk.grab == 4 ? -.42f : 0); roll = sk.grab == 1 ? -.3f : sk.grab == 2 ? .35f : sk.grab == 5 ? .3f : 0; }
    roll -= sk.roll; yaw = sk.shove * sk.sdir * go;       /* a kickflip lifts the edge under his toes, a heelflip the one under his heels */ { static float p_, r_, y_; if (sk.mode != was_mode && sk.mode == M_ROLL) p_ = 0; p_ += (pitch - p_) * minf(1, dt * 32); if (!sk.kicks) { r_ += (roll - r_) * minf(1, dt * 16); roll = r_; } else r_ = 0; y_ += (by - y_) * minf(1, dt * 14); pitch = p_; by = y_; }
    // ---- his frame
    float turn = sk.mode == M_GRIND ? sk.gyaw : sk.mode == M_ROLL ? sk.slide * 1.35f + sk.skid : 0; vec tf = f; if (turn) { f = vturn(f, n, turn); r = cross(n, f); } if (turned && on) { r = vmul(r, -1); f = vmul(f, -1); }
    R_ = r; N_ = n; F_ = f; O = base; if (sk.mode == M_ROLL || sk.mode == M_GRIND) { float a = sk.lean * clampf(sk.spd * .035f, .04f, .26f) + (sk.mode == M_GRIND ? sk.bal * .4f : 0) - sk.slide * .28f * (sk.spd > 3); N_ = vturn(n, tf, -a); R_ = vturn(r, tf, -a); F_ = vturn(f, tf, -a); }
    float cr = .2f, th = .42f, bob = sinf(t * 2.1f) * .006f, tw = .4f * go, hx = 0, hz = 0; vec hf, hb;                       // crouch, lean of the back, chest turn, where the hips sit, front and back hand (from the neck)
    float sp = minf(1, sk.spd * .08f); hf = V(.1f, -.27f, .13f); hb = V(.03f, -.28f, -.12f);
    if (sk.mode == M_ROLL) {
        cr = .16f + sp * .12f + absf(sk.lean) * .16f * sp; hf.y += absf(sk.lean) * .1f + sp * .05f; hf.z += sp * .05f; hb.z -= sp * .06f; hb.y += absf(sk.lean) * .14f;
        if (sk.crouch > .02f) { cr += (.86f - cr) * sk.crouch; th += .6f * sk.crouch; tw += -sk.wind * .75f * sk.crouch; hf = vlerp(hf, V(.13f, -.24f, .1f), sk.crouch); hb = vlerp(hb, V(-.1f, -.16f, -.22f), sk.crouch); hz = -.025f * go * sk.crouch; }
        if (sk.land_t > .02f) { float q = minf(1, sk.land_t * 1.5f); cr += (.95f - cr) * q; th += .5f * q; hf = vlerp(hf, V(.1f, -.14f, .33f), q); hb = vlerp(hb, V(-.04f, -.1f, -.34f), q); }
        if (sk.man_on) { cr = .34f; hz = -.09f * sk.man_on * go; hf = V(.08f, -.07f - sk.man * .12f, .38f); hb = V(-.05f, -.05f + sk.man * .12f, -.38f); }
        if (absf(sk.slide) > .05f) { float q = absf(sk.slide); cr += .35f * q; tw = tw * (1 - q) + (sk.slide > 0 ? -.9f : .9f) * q * .7f; hf = vlerp(hf, V(.05f, -.06f, .37f), q); hb = vlerp(hb, V(-.06f, -.03f, -.37f), q); }
        if (n.y < .85f) { cr += (.2f - cr) * .6f; th -= .2f; hf.z += .1f; hf.y += .12f; hb.y += .08f; hb.z -= .08f; }
        if (loud) { cr = maxf(cr, .5f); hf = V(.12f, -.04f, .36f); hb = V(-.08f, .03f, -.36f); }
    } else if (sk.mode == M_AIR) {
        float a = sk.air_t, rise = ease(a * 14), tuck = ease((a - .05f) * 8); if (sk.v.y < -3.5f && !sk.vert) tuck *= .62f; cr = .86f - .84f * rise + tuck * .72f; th = .5f + tuck * .15f; float lead = clampf(sk.spin_v * .13f, -1, 1); tw += lead * go * .9f; hf = V(.12f, -.15f + .1f * rise, .3f); hb = V(-.05f, -.12f + .12f * rise, -.31f);
        if (absf(lead) > .2f) { float q = absf(lead); hf = vlerp(hf, V(.2f, -.1f, lead > 0 ? .06f : .2f), q); hb = vlerp(hb, V(lead > 0 ? .1f : -.16f, -.06f, -.2f), q); }
        if (flip) { cr = .7f + .12f * sinf(fu * PI); hf.y += .04f; hb.y += .04f; } if (sk.vert) { cr = .42f; th = .35f; hf = V(.06f, -.02f, .32f); hb = V(-.04f, .06f, -.3f); }
        if (sk.grab) { cr = 1; th = 1.05f; }
    } else if (sk.mode == M_GRIND) { cr = loud ? .55f : .38f; float b_ = sk.bal * .2f; hf = V(.1f, -.09f - b_, .32f); hb = V(-.05f, -.05f + b_, -.33f); if (sk.gkind == 1) hz = .09f * go; if (sk.gkind == 2) hz = -.09f * go; if (sk.gkind == 3) tw = 0; }
    else if (hang && !sk.afoot) { float a = atan2f(dot(n, V(sk.f.x, 0, sk.f.z)), n.y); cr = .4f + .3f * clampf(a, -.6f, 1); th = .3f; tw = .7f * go; hf = V(.0f, .33f, .03f); hb = V(.04f, -.12f + .1f * clampf(-a, 0, 1), -.27f); }      // legs out in front on the way down, tucked on the way up
    else if (sk.mode == M_WALL) { cr = .42f; th = .3f; hf = V(.1f, -.02f, .34f); hb = V(-.04f, .04f, -.34f); }
    // ---- hips, back and head from those
    bool onboard = on && !walk && !(web && sk.afoot) && sk.mode != M_SLAM; vec bo = V(0, by, 0);
    if (onboard) {
        // the board's own axes, inside his frame
        float cp = cosf(pitch), sp_ = sinf(pitch), cy = cosf(yaw), sy = sinf(yaw), rr = roll; vec bz = V(sy * cp, sp_, cy * cp), bx = V(cy, 0, -sy), bu = cross(bz, bx); if (rr) { float C = cosf(rr), Q = sinf(rr); vec x = vsub(vmul(bx, C), vmul(bu, Q)); bu = vadd(vmul(bu, C), vmul(bx, Q)); bx = x; }
        float mid = .05f; vec ctr = V(0, by + mid, 0); if (sk.mode == M_AIR && !sk.grab && pitch * go > 0) ctr.y += pitch * go * .1f; if (sk.man_on || sk.mode == M_GRIND || sk.kick > .02f) { ctr.y += absf(sp_) * .142f; } if (flip) ctr.y += .03f + .05f * sinf(fu * PI); bo = vmad(ctr, bu, -mid);
        // feet: on the bolts, back one on the tail to load, front one sliding up as it pops
        float zf = .145f, zb = -.165f; if (sk.mode == M_ROLL) { zf -= sk.crouch * .09f; zb -= sk.crouch * .045f; } if (sk.mode == M_AIR) { zf = .05f + .1f * ease((airy - .04f) * 8); zb = -.21f + .05f * ease((airy - .12f) * 6); }
        for (int i = 0; i < 2; i++) { bool front = i == fr; float z = (front ? zf : zb) * go; g.foot[i] = vadd(vmad(vmad(ctr, bz, z), bu, DECK - mid + .045f), V(-.012f, 0, 0)); g.toe[i] = (front ? .3f : .05f) * go; }
        float ph = sk.push_t; if (ph > 0 && sk.mode == M_ROLL) {                // the kick
            float w = ease(ph * 8) * ease((1 - ph) * 7), st = clampf((ph - PUSH_ON) / (PUSH_OFF - PUSH_ON), 0, 1), dn = ph < PUSH_ON ? ease(ph / PUSH_ON) : 1 - ease((ph - PUSH_OFF) / (.84f - PUSH_OFF)); g.foot[bk] = V(key(PUSH, 8, ph, 1), key(PUSH, 8, ph, 2), key(PUSH, 8, ph, 3) * go); g.toe[bk] = 1.45f * go * w; g.toe[fr] = (.3f + 1.05f * w) * go; tw += .85f * w * go; cr += (.2f + dn * (.2f + .24f * st) - cr) * w; th += (.36f + .26f * dn - th) * w; hx = .045f * w; hz = .09f * w * go;      /* his weight stays over the foot on the board: that knee bends as the other leg reaches back */ float sw = clampf(g.foot[bk].z * go * 3, -1, 1);
            hf = vlerp(hf, V(.0f, -.22f, 0), w); hb = vlerp(hb, V(0, -.22f, 0), w); vec cd = chestdir(tw), ax = V(-cd.z, 0, cd.x); hf = vmad(hf, cd, (sw * .23f + .03f) * w); hb = vmad(hb, cd, (-sw * .23f + .03f) * w); hf.y += absf(sw) * .06f * w; hb.y += absf(sw) * .06f * w; hf = vmad(hf, ax, .15f * go * w); hb = vmad(hb, ax, -.15f * go * w); }
        if (flip) { float up = sinf(clampf(fu * 1.1f, 0, 1) * PI), fl = sinf(clampf(fu * 2.4f, 0, 1) * PI); g.foot[bk] = V(.02f, by + .15f + .14f * up, -.165f * go); g.foot[fr] = V(.02f - (sk.kicks >= 0 ? .15f : -.15f) * fl, by + .16f + .15f * up + .03f * fl, (.145f + .09f * fl) * go); g.toe[fr] = (sk.kicks > 0 ? 1.0f : sk.kicks < 0 ? -.5f : .3f) * fl * go + .2f * go; kf = minf(1, dt * 34); }
        else if (sk.mode != M_AIR || airy > .02f) kf = minf(1, dt * 40);
        if (sk.grab) { static const float at[6][3] = {{0}, {.075f, 0, -.02f}, {-.075f, 0, .04f}, {.02f, .03f, .245f}, {.02f, .03f, -.245f}, {-.075f, 0, -.06f}}; const float *q = at[sk.grab]; vec p = vadd(vmad(vmad(ctr, bx, q[0]), bu, q[1]), vmul(bz, q[2] * go)); bool front = sk.grab == 2 || sk.grab == 3; tw = (sk.grab == 1 ? .55f : sk.grab == 5 ? -.75f : sk.grab == 2 ? -.35f : sk.grab == 3 ? .5f : -.55f) * go; hz = (sk.grab == 3 ? .07f : sk.grab == 4 ? -.07f : 0) * go; hx = sk.grab == 5 || sk.grab == 2 ? .03f : 0; cr = 1.02f; th = sk.grab == 4 ? .85f : sk.grab >= 3 ? 1.15f : 1.1f;
            float hy = DECK + by * .45f + .045f + .455f - .27f * cr; vec hip = V(-.05f - .1f * cr + hx, hy, hz), nk = vadd(hip, V(sinf(th) * .3f, cosf(th) * .3f, 0)); vec q2 = vsub(p, nk); if (front) { hf = q2; hb = V(-.14f, .27f, -.24f); } else { hb = q2; hf = V(-.02f, .3f, .22f); } kh = minf(1, dt * 24); }
        cr = clampf(cr, 0, 1.05f); float hy = DECK + (sk.mode == M_AIR ? sk.grab ? by * .45f : by : 0) + .045f + .455f - .27f * cr + bob; g.hip = V(-.015f - .13f * cr + hx, hy, hz); vec cd = chestdir(tw); g.neck = vadd(g.hip, vadd(vmul(cd, sinf(th) * .3f), V(0, cosf(th) * .3f, 0))); g.head = vadd(g.neck, vadd(vmul(cd, .035f + .03f * sinf(th)), V(0, .1f, .02f * go))); g.tw = tw; g.hand[fr] = vadd(g.neck, V(hf.x, hf.y, hf.z * go)); g.hand[bk] = vadd(g.neck, V(hb.x, hb.y, hb.z * go)); (void)hx;
        // the board itself
        vec P = J(bo); if (dt > 0 || 1) { at_basis(P, Jd(bx), Jd(bu), Jd(bz), S / 8); draw_model(board_); }
    } else if (sk.mode == M_SLAM) {                                          // over he goes: tumbling while he has speed, then flat out
        static float whole; if (was_mode != M_SLAM) whole = !sk.backward && vlen(V(sk.v.x, 0, sk.v.z)) > 6 ? 2 * PI : 0; float q = sk.slam_t, T = whole ? .8f : .45f, u = clampf(q / T, 0, 1), rise = ease((q - SLAM_UP) / (SLAM_END - SLAM_UP)), e = ease(u * 3 - 2) * (1 - rise); vec s = vnorm(cross(V(0, 1, 0), f)); float A = q < SLAM_UP ? (whole + 1.48f) * (1 - (1 - u) * (1 - u)) : 1.48f * (1 - rise); if (sk.backward) A = -A; F_ = vturn(vnorm(V(f.x, 0, f.z)), s, A); N_ = cross(F_, s); R_ = s; O = vmad(vadd(sk.p, V(0, (.42f - .34f * e) * HT, 0)), N_, -.42f * HT); facing(&g, .42f - .1f * sinf(rise * PI), 0, .5f * (1 - e), 0); float w = q * 17, lim = 1 - ease(u * 1.4f - .4f);
        for (int i = 0; i < 2; i++) { float z = i ? 1 : -1; g.foot[i] = V(z * (.09f + .06f * sinf(w * .7f)), .1f - .06f * e - .055f * rise, .1f * sinf(w + i * 2) * lim + .02f); g.hand[i] = V(z * (.16f + .05f * sinf(w) * lim), g.neck.y + .12f * sinf(w * .8f + i * 2) * lim + (i ? .19f : .1f) * (1 - rise) - .2f * rise, .1f + .1f * cosf(w + i) * lim); } kb = kh = kf = minf(1, dt * 20);
        { float q7 = 6 * ease(q * 1.1f), y = .2f + 3 * ease(q * 1.1f); vec bx = V(cosf(q7), 0, -sinf(q7)), bu = vnorm(V(sinf(q7) * (1 - e), y, cosf(q7) * (1 - e))), bz = vnorm(cross(bx, bu)); bx = cross(bu, bz); at_basis(sk.body, bx, bu, bz, S / 8); } draw_model(board_);
    } else if (walk) {                                                       // on foot, the board under his arm
        static float land; static bool up_ = true; land = up_ && sk.ground ? .2f : maxf(0, land - dt); up_ = !sk.ground; float v = sk.spd, go_ = minf(1, v * .35f), rn = clampf((v - 4.8f) * .25f, 0, 1), q = land * 5, st = .6f - .22f * rn, A = (.3f + .02f * rn) * go_;
        O = sk.p; R_ = r; N_ = V(0, 1, 0); F_ = f; float sw[2], hy = .478f - .012f * go_ - .022f * rn - .12f * q + (.012f + .02f * rn) * go_ * sinf(sk.foot * 4 * PI + 2.6f) + bob * (1 - go_); facing(&g, hy, 0, .05f + .06f * go_ + .24f * rn + .3f * q, 0);
        for (int i = 0; i < 2; i++) {                                        // one foot on the ground, going back as fast as he goes forward, while the other comes through
            float z = i ? 1 : -1, u = sk.foot + i * .5f; u -= floorf(u); bool down = u < st; float w = down ? 0 : (u - st) / (1 - st), at = down ? A * (1 - 2 * u / st) : -A * cosf(w * PI); sw[i] = -A * cosf((u - st * .5f) * 2 * PI + PI);
            g.foot[i] = V(z * (.05f - .015f * rn), .045f + (down ? maxf(0, u / st - .75f) * .16f * go_ : sinf(minf(1, w * 1.25f) * PI * .8f) * (.07f + .15f * rn) * go_), at - .04f * rn);
            g.hand[i] = vadd(g.neck, V(z * (.125f - .02f * rn), -.3f + .1f * rn + absf(sw[i]) * .12f, .03f + .07f * rn)); }
        if (!sk.ground) { float up = clampf(sk.v.y * .12f, -1, 1), sp_ = clampf(-sk.v.y * .06f, 0, 1); facing(&g, .49f, 0, .16f + .25f * sp_, 0); g.foot[0] = V(-.055f, .1f + .03f * up, -.13f - .05f * up); g.foot[1] = V(.055f, .17f + .07f * up, .1f + .03f * up); g.hand[1] = vadd(g.neck, V(.22f, -.05f + .1f * sp_, .1f - .12f * sp_)); sw[1] = 0; }
        else g.hand[1].z -= sw[0] * -.55f;
        if (on) { float k = sk.ground ? sw[1] * .3f : 0; vec bc = V(-.185f, g.neck.y - .27f, .02f + k), bf = vnorm(V(0, .12f - k * .8f, 1)), bn = V(-1, 0, 0), P = J(vadd(bc, V(.045f, 0, 0))); at_basis(P, Jd(vnorm(cross(bn, bf))), Jd(bn), Jd(bf), S / 8); draw_model(board_); g.hand[0] = vadd(bc, V(-.035f, -.045f, .03f)); } else g.hand[0].z -= sw[1] * -.55f;
        kf = sk.ground ? 1 : minf(1, dt * 16); kb = minf(1, dt * 22);
    } else if (hang && sk.afoot) {                                           // on the web without the board under him: legs trail on the way down, and swing through on the way up
        float a = clampf(atan2f(dot(n, V(sk.f.x, 0, sk.f.z)), n.y), -.9f, .9f); O = base; R_ = r; N_ = n; F_ = f; facing(&g, .47f, .02f, .12f, 0); for (int i = 0; i < 2; i++) { float z = i ? 1 : -1; g.foot[i] = V(z * .045f, .09f + absf(a) * .12f + (i ? .05f : 0), -.1f - a * .34f + (i ? .07f : 0)); }
        g.hand[1] = vadd(g.neck, V(.05f, .33f, .02f)); g.hand[0] = vadd(g.neck, V(-.2f, -.16f, .02f)); if (on) { vec bc = V(-.185f, g.neck.y - .27f, 0), bn = V(-1, 0, 0), bf = vnorm(V(0, .25f, 1)); at_basis(J(vadd(bc, V(.045f, 0, 0))), Jd(vnorm(cross(bn, bf))), Jd(bn), Jd(bf), S / 8); draw_model(board_); g.hand[0] = vadd(bc, V(-.035f, -.045f, .03f)); }
    }
    else {                                                                   // sitting in something
        static const float sit[N_RIDE] = {.27f, .5f, 1.05f, .5f, .95f}; bool air = sk.mode == M_AIR; float l = sk.lean * .08f; facing(&g, .14f + (air ? .04f : 0), -.1f, sk.crouch * .5f + (sk.push_t > 0 ? sinf(sk.push_t * PI) * .45f : 0), 0); g.neck.x -= l; g.head.x -= l * 1.5f; if (hang) air = true; for (int i = 0; i < 2; i++) { float z = i ? 1 : -1; g.foot[i] = V(z * .1f, .03f + (air ? .1f : 0), .25f); g.hand[i] = air ? V(z * .3f, g.neck.y + .2f, .05f) : V(z * .27f, g.neck.y - .16f - z * sk.lean * .12f, sk.push_t > 0 ? .15f * cosf(sk.push_t * 6.3f) : .06f); }
        if (hang) g.hand[1] = vadd(g.neck, V(.04f, .33f, .02f)); O = vmad(base, n, sit[ride] * S); R_ = r; N_ = n; F_ = f; vec bf = f, br = r; if (ride == R_CHAIR && air && !hang) { F_ = bf = vturn(f, n, sk.air_t * 9); R_ = br = cross(n, F_); } at_basis(base, br, n, bf, S / 8); draw_model(rides_[ride]);
    }
    // ---- a body has weight: every part follows a little behind
    if (was_mode != sk.mode && sk.mode == M_SLAM) rig = g; was_mode = sk.mode;
    ease_to(&rig.hip, g.hip, minf(1, kb * 1.4f)); ease_to(&rig.neck, g.neck, kb); ease_to(&rig.head, g.head, kb); rig.tw += (g.tw - rig.tw) * minf(1, dt * 13); for (int i = 0; i < 2; i++) { ease_to(&rig.foot[i], g.foot[i], kf); ease_to(&rig.hand[i], g.hand[i], kh); rig.toe[i] += (g.toe[i] - rig.toe[i]) * minf(1, dt * 16); }
    { vec d = vsub(rig.neck, rig.hip); float l = vlen(d); if (l > .01f) { vec q = vmad(rig.hip, d, .3f / l); rig.head = vadd(rig.head, vsub(q, rig.neck)); rig.neck = q; } }       // backs do not stretch either
    person3(&rig, c); if (hang) web_line(J(rig.hand[on && !sk.afoot ? fr : 1]));
    { bool feet = walk || (web && sk.afoot); shadow(vadd(sk.p, V(0, .1f, 0)), feet ? V(eye_r.x, 0, eye_r.z) : f, (feet ? .34f : on ? .42f : .9f) * S, (feet ? .5f : on ? .85f : 1.4f) * S); }
}

// ---------------------------------------------------------------- everything else that moves
static void folk(float t) {
    enum { N = 26 }; static float a[N], z0[N], x[N]; if (!z0[0]) for (int i = 0; i < N; i++) { a[i] = hashf(i, 3, 70); z0[i] = 90 + i * 18 + a[i] * 9; float w = hashf(i, 4, 70) * 8 + (i % 5 == 0 ? 22 : 0); for (int k = 0; k < 24; k++) { x[i] = cut_x(z0[i]) + (i & 1 ? 1 : -1) * (22.7f + w + (k & 1 ? -.7f : .7f) * ((k + 1) / 2)); bool ok = absf(x[i] - cut_x(z0[i])) > 17.5f; for (float z = -10; ok && z <= 10; z += .8f) { vec p = V(x[i] + cut_x(z0[i] + z) - cut_x(z0[i]), .7f, z0[i] + z); world_near(p); ok = world_hit(p).d > .6f; } if (ok) break; } world_dirty(); }
    int ez = (int)cam.p.z; for (int i = 0; i < N; i++) { int dz = (int)z0[i] - ez; if (dz > 110 || dz < -110) continue; vec p = V(x[i], -.1f, z0[i]); float d; if (!seen(p, 9, &d) || d > 105) continue; p.z += sinf(t * (.06f + a[i] * .05f) + i) * 9; p.x += cut_x(p.z) - cut_x(z0[i]); vec q = vsub(p, sk.p); float L = vlen(q); if (L < 3.2f && L > .01f) p = vmad(p, V(q.x / L, 0, q.z / L), 3.2f - L);
        float v = cosf(t * (.06f + a[i] * .05f) + i), way = v > 0 ? 0 : PI; int fr = (int)(t * 3.4f + i) & 3; if (L < 8 && sk.spd > 9) { fr = 4; way = atan2f(q.x, q.z) + PI; }       // they jump clear, and say so
        { vec q = vsub(p, cam.p); if (q.x * q.x + q.z * q.z < 14) continue; }      // never right in front of the lens
        int d4 = (int)((way - cam.look) * (2 / PI) + 100.5f) & 3, face = d4 == 3 ? 1 : d4, k = (i * 7 + 3) % 5, u0 = d4 == 3 ? 32 : 0, v0 = (face * 5 + fr) * 64; at_world(p); pen_tex(TX_FOLK + k, 31, 0x7FFF, 48 + i % 4); vec s = vmul(vnorm(V(eye_r.x, 0, eye_r.z)), .94f), A = vsub(p, s), B = vadd(p, s), h = V(0, 3.72f, 0); quad_uv(A, B, vadd(B, h), vadd(A, h), u0, v0, 32 - u0, v0 + 64); }
}
static void water(float t) {
    static const float z0[3] = {301, 437, 520}, z1[3] = {437, 520, 632}; for (int i = 0; i < 3; i++) { if (valve_open[i]) continue; for (float z = z0[i]; z < z1[i]; z += 17) { if (absf(z - cam.p.z) > far_view) continue; float e = minf(z + 17, z1[i]), d; vec m = V(cut_x(z + 8), WATER_Y, z + 8); if (!seen(m, 20, &d)) continue; at_world(m); pen(5, 0x7E4C, 31, 0); float a = cut_x(z), b = cut_x(e), W = 15.1f; quad(V(a - W, WATER_Y, z), V(b - W, WATER_Y, e), V(b + W, WATER_Y, e), V(a + W, WATER_Y, z)); if (d > 62) continue; pen(28, 0x7FFF, 31, 0); for (int k = 0; k < 5; k++) { float u = hashf(k, (int)z, 5), v = hashf(k, (int)z, 6), l = .8f + sinf(t * 1.3f + k * 2 + z) * .7f; if (l < .3f) continue; float x = m.x + (u - .5f) * 26, zz = z + v * 16; quad(V(x - l, WATER_Y + .03f, zz), V(x - l, WATER_Y + .03f, zz + .14f), V(x + l, WATER_Y + .03f, zz + .14f), V(x + l, WATER_Y + .03f, zz)); } } }
}
static void put(Model m, vec p, float yaw, float s) { float a = sinf(yaw), c = cosf(yaw); at_basis(p, V(c, 0, -a), V(0, 1, 0), V(a, 0, c), s / 8); draw_model(m); }
void things_draw(float t) {
    float d; folk(t); water(t);
    if (guard.state >= 0 && seen(guard.p, 3, &d) && d < 170) { float k = sk.loud > 0 ? 4 : 1, a = guard.yaw; vec p = guard.p, f = V(sinf(a), 0, cosf(a)), r = V(f.z, 0, -f.x); int d4 = way(a, 4), face = d4 == 3 ? 1 : d4, u0 = d4 == 3 ? 32 : 0, v0 = (face * 5 + ((int)(guard.walk * 4) & 3)) * 64; shadow(vadd(p, V(0, .2f, 0)), f, .5f, .5f);
        vec s = vmul(vnorm(V(eye_r.x, 0, eye_r.z)), 1.02f * k), h = V(0, 4.05f * k, 0), A = vsub(p, s), B = vadd(p, s); A.y -= .1f; B.y -= .1f; at_world(p); pen_tex(TX_FOLK, 31, 0x7FFF, 52); quad_uv(A, B, vadd(B, h), vadd(A, h), u0, v0, 32 - u0, v0 + 64);       // hat, coat, and a torch when he has seen you
        if (guard.state == 1) { vec e = vmad(p, f, 9); e.y += .09f; pen(27, 0x4FFF, 32, 2); quad(vmad(vadd(p, V(0, .09f, 0)), f, 1.6f), vmad(e, r, -2.6f), vmad(e, f, 1.4f), vmad(e, r, 2.6f)); } }
    for (int i = 0; i < N_VALVE; i++) { vec p = valve_at[i]; if (i == 2) p.x = cut_x(p.z) - 21.5f; if (!seen(p, 3, &d) || d > 170) continue; put(post_, p, 0, 1); vec c = V(p.x, p.y + 2.1f, p.z - .4f); float a = (valve_open[i] ? 6.3f : 0) + (sk.valve == i + 1 ? sk.valve_u * 6.3f : 0); at_basis(c, V(cosf(a), sinf(a), 0), V(-sinf(a), cosf(a), 0), V(0, 0, 1), .125f); draw_model(wheel_); }
    if (pill_on && sk.loud <= 0) { vec p = pill_at[pill_i]; p.y += 1.3f + sinf(t * 2.5f) * .15f; if (seen(p, 2, &d) && d < 160) { float a = t * 2; at_basis(p, V(cosf(a), 0, -sinf(a)), vnorm(V(sinf(a) * .5f, 1, cosf(a) * .5f)), vnorm(V(sinf(a), -.5f, cosf(a))), d > 60 ? .4f : .2f); draw_model(pill_); } }
    for (int i = 0; i < N_PROP; i++) { const Prop *q = &props[i]; vec p = V(q->x, q->y, q->z); if (q->kind == P_NONE || !seen(p, 3, &d)) continue; put(q->kind == P_PLANK ? plank_ : q->kind == P_BARRIER ? barrier_ : cone_, p, q->yaw, 1); }
    if (sk.loud > 0) {
        vec q[10]; { float c = cosf(t * 1.5f), d = sinf(t * 1.5f); for (int k = 0; k < 10; k++) { float r = k & 1 ? .45f : .9f, e = c * .80902f - d * .58779f; q[k] = vadd(vmul(eye_r, c * r), vmul(eye_u, d * r)); d = d * .80902f + c * .58779f; c = e; } }       // one star, stamped everywhere
        int z0 = (int)(sk.p.z / 9); for (int i = -1; i < 12; i++) { float z = (z0 + i) * 9; vec p = V(cut_x(z) + (hashf(1, z0 + i, 1) - .5f) * 34, 4 + hashf(2, z0 + i, 2) * 18, z); if (!seen(p, 2, &d)) continue; at_world(p); static const uint16_t sc_[3] = {0x03FF, 0x451F, 0x7FE5}; int c = (z0 + i) % 3; if (c < 0) c = 0; pen(31, sc_[c], 56 + c, 3); for (int k = 0; k < 10; k += 2) quad(p, vadd(p, q[(k + 9) % 10]), vadd(p, q[k]), vadd(p, q[k + 1])); } }
    for (int i = 0; i < N_TAG; i++) { const Tag *g = &tags[i]; if (!g->on || !seen(g->p, 6, &d)) continue; vec s = vnorm(cross(V(0, 1, 0), g->n)), p = vmad(g->p, g->n, .12f); s = vmul(s, 6.5f); at_world(p); pen_tex(TX_TAG, 31, 0x7FFF, 47); quad_uv(vadd(vsub(p, s), V(0, -1.6f, 0)), vadd(vadd(p, s), V(0, -1.6f, 0)), vadd(vadd(p, s), V(0, 1.7f, 0)), vadd(vsub(p, s), V(0, 1.7f, 0)), g->word * 128 + 120, 0, g->word * 128, 32); }
    // sparks, dust and confetti
    bool sp = sk.mode == M_GRIND, dust = sk.land_t > .1f, party = sk.loud > 0; if (sp || dust || party) { at_world(sk.p); int n = party ? 12 : sp ? 10 : 6, f = (int)(t * 24); static const uint16_t pc[4] = {0x03FF, 0x451F, 0x7FE5, 0x7FFF}; for (int i = 0; i < n; i++) { float a = hashf(i, f, 1), b = hashf(i, f, 2), c = hashf(i, f, 3); if ((i & 3) == 0 || party) pen(31, pc[i & 3], 45, 3); vec p = sp || party ? vadd(vmad(sk.p, sk.f, -.3f - a * 2.4f), V((b - .5f) * 1.2f * a, .15f + c * a * 1.3f, (c - .5f) * a)) : vadd(sk.p, V((a - .5f) * 2.4f, .1f + b * .4f, (c - .5f) * 2.4f)); float s = .04f + b * .06f; vec x = vmul(eye_r, s), y = vmul(eye_u, s); quad(p, vadd(p, x), vadd(vadd(p, x), y), vadd(p, y)); } }
}
