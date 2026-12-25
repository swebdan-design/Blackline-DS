#include "world.h"
#include "mesh.h"
#include <string.h>
float sin_tab[1026];
void sin_init(void) { if (sin_tab[256] == 1) return; for (int i = 0; i < 1026; i++) sin_tab[i] = (sinf)(i * (2 * PI / 1024)); sin_tab[256] = 1; sin_tab[0] = sin_tab[512] = sin_tab[1024] = 0; sin_tab[768] = -1; }
FAST float fsin(float a) { a *= 1024 / (2 * PI); int i = (int)a; if (a < i) i--; float u = a - i; i &= 1023; return sin_tab[i] + (sin_tab[i + 1] - sin_tab[i]) * u; }

const Rect SQUARE = {36, 112, 150, 258}, TANKS = {-120, -36, 318, 428};
Shape shapes[MAX_SHAPE]; int n_shape;
Edge edges[MAX_EDGE]; int n_edge, n_edge_fixed;
Tower towers[MAX_TOWER]; int n_tower;
const vec valve_at[N_VALVE] = {{-21.5f, 0, 306}, {21.5f, 0, 428}, {-8.3f, 0, 526}};
uint8_t valve_open[N_VALVE];
Prop props[N_PROP];
static const float bridge_z[3] = {118, 292, 446};
#define BRIDGE_W 9.f

float cut_x(float z) { return z < 430 ? 0 : 13 * (1 - cosf(minf(1, (z - 430) / 190) * PI)); }
float cut_dx(float z) { return z < 430 || z > 620 ? 0 : 13 * PI / 190 * sinf((z - 430) / 190 * PI); }
// each valve drains the stretch beyond its bridge
bool flooded(float z) { return z > 301 && (z < 437 ? !valve_open[0] : z < 520 ? !valve_open[1] : !valve_open[2]); }

// ---------------------------------------------------------------- distance
static uint8_t near_s[64]; static int n_near; static uint16_t near_e[96]; static int n_neare; static vec near_p = {1e9f, 0, 0};
bool world_float; void world_dirty(void) { near_p.x = 1e9f; }
void world_near(vec p) {
    if (absf(p.x - near_p.x) + absf(p.z - near_p.z) + absf(p.y - near_p.y) < 3) return;
    near_p = p; n_near = n_neare = 0;
    for (int i = 0; i < n_shape && n_near < 64; i++) {
        const Shape *s = &shapes[i]; float r = s->r + 11;
        if (s->on && absf(p.x - s->x) < r && absf(p.z - s->z) < r) near_s[n_near++] = i;
    }
    for (int i = 0; i < n_edge && n_neare < 96; i++) {
        const Edge *e = &edges[i]; if (!e->on) continue;
        float mx = (e->a.x + e->b.x) * .5f, mz = (e->a.z + e->b.z) * .5f, rx = absf(e->a.x - e->b.x) * .5f + 8, rz = absf(e->a.z - e->b.z) * .5f + 8;
        if (absf(p.x - mx) < rx && absf(p.z - mz) < rz) near_e[n_neare++] = i;
    }
}
static inline void keep(Hit *h, float d, float nx, float ny, float nz, int kind, int shape) {
    if (d < h->d) { h->d = d; h->n = V(nx, ny, nz); h->kind = kind; h->shape = shape; }
}
// stretch a flat outline (distance d2, outward nx ny) along an axis: w is how far past the ends we are
static inline void along(Hit *h, float d2, vec n2, float w, vec nw, int kind, int id) {
    if (w <= 0) { if (d2 > w) keep(h, d2, n2.x, n2.y, n2.z, kind, id); else keep(h, w, nw.x, nw.y, nw.z, K_FLAT, id); return; }
    if (d2 <= 0) { keep(h, w, nw.x, nw.y, nw.z, K_FLAT, id); return; }
    float l = vsqrt(d2 * d2 + w * w); if (l >= h->d) return;
    vec n = vmul(vadd(vmul(n2, d2), vmul(nw, w)), 1 / l); keep(h, l, n.x, n.y, n.z, K_FLAT, id);
}
static void hit_shape(Hit *h, const Shape *s, int id, vec p) {
    float x = p.x - s->x, z = p.z - s->z;
    switch (s->type) {
    case S_BOX: {
        float y = p.y - s->y, ax = absf(x) - s->hx, ay = absf(y) - s->hy, az = absf(z) - s->hz;
        if (ax > h->d || ay > h->d || az > h->d) return;
        float sx = x < 0 ? -1 : 1, sy = y < 0 ? -1 : 1, sz = z < 0 ? -1 : 1;
        if (ax <= 0 && ay <= 0 && az <= 0) {
            if (ay >= ax && ay >= az) keep(h, ay, 0, sy, 0, K_FLAT, id); else if (ax >= az) keep(h, ax, sx, 0, 0, K_FLAT, id); else keep(h, az, 0, 0, sz, K_FLAT, id);
            return;
        }
        ax = maxf(ax, 0); ay = maxf(ay, 0); az = maxf(az, 0); float d2 = ax * ax + ay * ay + az * az;
        if (h->d > 0 && d2 >= h->d * h->d) return;
        float d = vsqrt(d2), k = d > 1e-4f ? 1 / d : 0; keep(h, d, sx * ax * k, sy * ay * k, sz * az * k, K_FLAT, id);
        break; }
    case S_RAMP: {
        float top = s->y + s->a * x + s->b * z, k = s->hy, dt = (p.y - top) * k, ax = absf(x) - s->hx, az = absf(z) - s->hz;   // hy holds the slope's scale
        if (ax > 0 || az > 0) { if (p.y > top && maxf(ax, az) < .02f) return; float w = maxf(ax, az); if (dt > 0) w = vsqrt(w * w + dt * dt); if (ax > az) keep(h, w, x < 0 ? -1 : 1, 0, 0, K_FLAT, id); else keep(h, w, 0, 0, z < 0 ? -1 : 1, K_FLAT, id); return; }
        float in = maxf(ax, az); if (dt > in) keep(h, dt, -s->a * k, k, -s->b * k, K_FLAT, id);
        else if (ax > az) keep(h, ax, x < 0 ? -1 : 1, 0, 0, K_FLAT, id); else keep(h, az, 0, 0, z < 0 ? -1 : 1, K_FLAT, id);
        break; }
    case S_PYRAMID: {                                                   // four sloping sides and a flat top
        float k = s->b, y = p.y - s->y, dx = (absf(x) - s->hx + y * s->a) * k, dz = (absf(z) - s->hz + y * s->a) * k, dy = y - s->hy;
        if (dy >= dx && dy >= dz) keep(h, dy, 0, 1, 0, K_FLAT, id); else if (dx > dz) keep(h, dx, x < 0 ? -k : k, s->a * k, 0, K_FLAT, id); else keep(h, dz, 0, s->a * k, z < 0 ? -k : k, K_FLAT, id);
        break; }
    case S_QUARTER: {                                                   // curves up in direction dir, with a deck behind the lip
        float u = s->dir * x, y = p.y - s->y, R = s->a, lip = s->b, top = s->hy, end = lip + 2.4f, w = absf(z) - s->hz, d2; vec n2; int kind = K_CURVE;
        if (u < 0) return;
        if (u <= lip && y <= top + .02f) { float a = u, b = y - R, l = vsqrt(a * a + b * b); d2 = R - l; n2 = l > .01f ? V(-s->dir * a / l, -b / l, 0) : V(0, 1, 0); }
        else if (u <= lip) { float a = lip - u, b = y - top; d2 = vsqrt(a * a + b * b); if (d2 < .01f) d2 = .01f; n2 = V(-s->dir * a / d2, b / d2, 0); }
        else if (u <= end) { d2 = y - top; n2 = V(0, 1, 0); kind = K_FLAT; if (u - end > d2) { d2 = u - end; n2 = V(s->dir, 0, 0); } }
        else { float a = u - end, b = maxf(0, y - top); d2 = vsqrt(a * a + b * b); if (d2 < .001f) d2 = .001f; n2 = V(s->dir * a / d2, b / d2, 0); kind = K_FLAT; }
        along(h, d2, n2, w, V(0, 0, z < 0 ? -1 : 1), kind, id);
        break; }
    case S_BOWL: {                                                      // a round pool standing on the street
        float q = vsqrt(x * x + z * z), k = q > .01f ? 1 / q : 0, nx = x * k, nz = z * k, y = p.y - s->y, r = s->a, R = 5, f = r - R;
        if (q < f) keep(h, y - .2f, 0, 1, 0, K_CURVE, id);
        else if (q < r && y <= 5.2f) { float a = q - f, b = y - 5.2f, l = vsqrt(a * a + b * b); if (l > .01f) keep(h, R - l, -nx * a / l, -b / l, -nz * a / l, K_CURVE, id); }
        else if (q < r) { float a = r - q, b = y - 5.2f, l = maxf(.01f, vsqrt(a * a + b * b)); keep(h, l, -nx * a / l, b / l, -nz * a / l, K_CURVE, id); }
        else if (q < r + 2) { float dy = y - 5.2f, dq = q - r - 2; if (dy > dq) keep(h, dy, 0, 1, 0, K_FLAT, id); else keep(h, dq, nx, 0, nz, K_FLAT, id); }
        else { float a = q - r - 2, b = maxf(0, y - 5.2f), l = maxf(.001f, vsqrt(a * a + b * b)); keep(h, l, nx * a / l, b / l, nz * a / l, K_FLAT, id); }
        break; }
    }
}
Hit world_hit(vec p) {
    Hit h = {1e9f, {0, 1, 0}, K_FLAT, -1};
    float X = p.x - cut_x(p.z), a = absf(X), s = X < 0 ? -1 : 1;
    if (p.z < PIPE_END) {                                               // inside the pipe, or in the wall around its mouth
        float y = p.y + CUT_R - PIPE_R, q = vsqrt(X * X + y * y);
        if (q < PIPE_R + .5f || p.z < PIPE_END - 2) { float k = q > .01f ? 1 / q : 0; keep(&h, PIPE_R - q, -X * k, -y * k, 0, K_CURVE, -2); keep(&h, p.z + 34, 0, 0, 1, K_FLAT, -2); }
        else { keep(&h, p.z - PIPE_END, 0, 0, 1, K_FLAT, -2); for (int i = 0; i < n_near; i++) hit_shape(&h, &shapes[near_s[i]], near_s[i], p); }
        return h;
    }
    if (p.z < PIPE_END + 4 && a < 40) { float y = p.y + CUT_R - PIPE_R; if (X * X + y * y > PIPE_R * PIPE_R && p.y < 22) keep(&h, p.z - PIPE_END, 0, 0, 1, K_FLAT, -2); }
    if (p.y > 0) {
        if (a >= CUT_LIP) keep(&h, p.y, 0, 1, 0, K_FLAT, -1);
        else { float u = CUT_LIP - a, l = maxf(.01f, vsqrt(u * u + p.y * p.y)); keep(&h, l, -s * u / l, p.y / l, 0, K_CURVE, -1); if (a < CUT_F + 2) keep(&h, p.y + CUT_R, 0, 1, 0, K_CURVE, -1); }
    } else if (a <= CUT_F) keep(&h, p.y + CUT_R, 0, 1, 0, K_CURVE, -1);
    else if (a > CUT_LIP + 1) keep(&h, p.y, 0, 1, 0, K_FLAT, -1);
    else { float u = a - CUT_F, l = vsqrt(u * u + p.y * p.y); if (l < .01f) l = .01f; if (l > CUT_R && a > CUT_LIP && p.y > CUT_R - l) keep(&h, p.y, 0, 1, 0, K_FLAT, -1); else keep(&h, CUT_R - l, -s * u / l, -p.y / l, 0, K_CURVE, -1); }
    if (world_float && a < CUT_LIP && flooded(p.z)) keep(&h, p.y - WATER_Y, 0, 1, 0, K_WATER, -1);
    if (h.shape == -1 && h.n.x) { h.n.z = -h.n.x * cut_dx(p.z); }
    keep(&h, WORLD_LEN - 8 - p.z, 0, 0, -1, K_FLAT, -1);
    keep(&h, 190 - p.x, -1, 0, 0, K_FLAT, -1); keep(&h, 190 + p.x, 1, 0, 0, K_FLAT, -1);
    for (int i = 0; i < n_near; i++) hit_shape(&h, &shapes[near_s[i]], near_s[i], p);
    return h;
}
float world_roof(vec p) {
    float y = 1e6f; for (int i = 0; i < n_near; i++) { const Shape *s = &shapes[near_s[i]]; float lo = s->y - s->hy; if (s->type == S_BOX && lo > p.y && lo < y && absf(p.x - s->x) < s->hx + 1 && absf(p.z - s->z) < s->hz + 1) y = lo; } return y;
}
int edge_find(vec p, float reach, float *t, vec *at) {
    int best = -1; float bd = reach * reach;
    for (int i = 0; i < n_neare; i++) {
        const Edge *e = &edges[near_e[i]]; if (!e->on) continue;
        vec d = vsub(e->b, e->a), q = vsub(p, e->a); float L = dot(d, d), u = clampf(dot(q, d) / L, 0, 1); vec c = vmad(e->a, d, u), o = vsub(p, c); float k = dot(o, o);
        if (k < bd) { bd = k; best = near_e[i]; *t = u; *at = c; }
    }
    return best;
}

// ---------------------------------------------------------------- solid parts
static Shape *shape(int type, float x, float y, float z, float hx, float hy, float hz) {
    if (n_shape >= MAX_SHAPE) return &shapes[MAX_SHAPE - 1];
    Shape *s = &shapes[n_shape++]; *s = (Shape){.type = type, .on = 1, .x = x, .y = y, .z = z, .hx = hx, .hy = hy, .hz = hz, .r = maxf(hx, hz)}; return s;
}
static Edge *edge(vec a, vec b, int kind) { if (n_edge >= MAX_EDGE) return &edges[MAX_EDGE - 1]; edges[n_edge] = (Edge){a, b, kind, 0, 1}; return &edges[n_edge++]; }
// a line you can see and grind
static void coping(vec a, vec b, int kind, float w) { edge(a, b, kind); m_bar(a, b, w, M_EDGE); }

// anything standing on the ground is solid far below it too, so the way out is never down
static void block(float x, float z, float hx, float hz, float y0, float y1) { if (y0 > -.6f || y0 < -5.5f) y0 -= 60; shape(S_BOX, x, (y0 + y1) / 2, z, hx, (y1 - y0) / 2, hz); }
static void solid_box(float x, float z, float hx, float hz, float y0, float y1, Mat side, Mat top) { block(x, z, hx, hz, y0, y1); m_box(x, z, hx, hz, y0, y1, side, top); }
static void ledge(float x, float z, float hx, float hz, float y0, float h, int id) {
    float y = y0 + h; solid_box(x, z, hx, hz, y0, y, mat(1, 0x4A9F, id), mat(25, 0x3F7F, 40 + (id & 1)));
    for (int s = -1; s <= 1; s += 2) { coping(V(x + s * hx, y, z - hz), V(x + s * hx, y, z + hz), E_LEDGE, .11f); if (hx > .8f) coping(V(x - hx, y, z + s * hz), V(x + hx, y, z + s * hz), E_LEDGE, .11f); else m_bar(V(x - hx, y, z + s * hz), V(x + hx, y, z + s * hz), .11f, M_EDGE); }
}
static void rail(vec a, vec b, float y0, float y1) {
    edge(a, b, E_RAIL); m_bar(a, b, .12f, M_EDGE); int n = 1 + (int)(vlen(vsub(b, a)) / 5);
    for (int i = 0; i <= n; i++) { float u = (float)i / n; vec q = vlerp(a, b, u); m_post(q.x, q.z, .08f, y0 + (y1 - y0) * u, q.y, mat(16, 0x5294, 36)); }
}
// a sloping top: y0 at one end, y1 at the other, along x (axis 0) or z (axis 1)
static void ramp(float x, float z, float hx, float hz, float y0, float y1, int axis, Mat top, int id) {
    float k = (y1 - y0) / (2 * (axis ? hz : hx)); Shape *s = shape(S_RAMP, x, (y0 + y1) / 2, z, hx, 1 / vsqrt(1 + k * k), hz); if (axis) s->b = k; else s->a = k;
    float a = axis ? y0 : y0, b = axis ? y0 : y1, c = y1, d = axis ? y1 : y0;   // corners: -x-z, +x-z, +x+z, -x+z
    float lo = minf(y0, y1) - .3f; if (lo < 0 && lo > -1) lo = 0; vec A = V(x - hx, a, z - hz), B = V(x + hx, b, z - hz), C = V(x + hx, c, z + hz), D = V(x - hx, d, z + hz);
    m_quad(A, B, C, D, V(0, 1, 0), top); Mat w = mat(2, 0x318C, id);
#define DOWN(p) V((p).x, lo, (p).z)
    m_quad(A, B, DOWN(B), DOWN(A), V(0, 0, -1), w); m_quad(D, C, DOWN(C), DOWN(D), V(0, 0, 1), w); m_quad(A, D, DOWN(D), DOWN(A), V(-1, 0, 0), w); m_quad(B, C, DOWN(C), DOWN(B), V(1, 0, 0), w);
}
static void quarter(float x, float z, float hz, int dir, float R, int id) {
    float th = 1.45f, lip = R * sinf(th), top = R * (1 - cosf(th)); Shape *s = shape(S_QUARTER, x, 0, z, lip + 3, top, hz); s->dir = dir; s->a = R; s->b = lip;
    float px = 0, py = 0; for (int i = 1; i <= 5; i++) { float t = i * th / 5, qx = R * sinf(t), qy = R * (1 - cosf(t)); m_quad(V(x + dir * px, py, z - hz), V(x + dir * px, py, z + hz), V(x + dir * qx, qy, z + hz), V(x + dir * qx, qy, z - hz), V(-dir, 1, 0), mat(dir > 0 ? 9 + i * 3 : 15 - i * 2, 0x5F3E - 0, id));
        for (int e = -1; e <= 1; e += 2) m_quad(V(x + dir * px, py, z + e * hz), V(x + dir * qx, qy, z + e * hz), V(x + dir * qx, 0, z + e * hz), V(x + dir * px, 0, z + e * hz), V(0, 0, e), mat(1, 0x318C, id + 1)); px = qx; py = qy; }
    float e = lip + 2.4f; m_quad(V(x + dir * lip, top, z - hz), V(x + dir * lip, top, z + hz), V(x + dir * e, top, z + hz), V(x + dir * e, top, z - hz), V(0, 1, 0), mat(25, 0x421F, id + 2));
    m_quad(V(x + dir * e, top, z - hz), V(x + dir * e, top, z + hz), V(x + dir * e, 0, z + hz), V(x + dir * e, 0, z - hz), V(dir, 0, 0), mat(1, 0x318C, id + 1));
    for (int q = -1; q <= 1; q += 2) m_quad(V(x + dir * lip, top, z + q * hz), V(x + dir * e, top, z + q * hz), V(x + dir * e, 0, z + q * hz), V(x + dir * lip, 0, z + q * hz), V(0, 0, q), mat(1, 0x318C, id + 1));
    coping(V(x + dir * lip, top + .05f, z - hz), V(x + dir * lip, top + .05f, z + hz), E_COPING, .15f);
}
static void bowl(float x, float z, float r, int id) {
    Shape *s = shape(S_BOWL, x, 0, z, r + 2, 5, r + 2); s->a = r; enum { N = 16 }; float co[N + 1], si[N + 1];
    for (int i = 0; i <= N; i++) { co[i] = cosf(i * 2 * PI / N); si[i] = sinf(i * 2 * PI / N); }
#define RING(i, q, y) V(x + co[i] * (q), y, z + si[i] * (q))
    for (int i = 0; i < N; i++) {
        vec out = V(co[i] + co[i + 1], 0, si[i] + si[i + 1]), in = vmul(out, -1); in.y = .6f;
        m_quad(RING(i, r + 2, 0), RING(i + 1, r + 2, 0), RING(i + 1, r + 2, 5.2f), RING(i, r + 2, 5.2f), out, mat(i & 1 ? 3 : 5, 0x7E0A, id));
        m_quad(RING(i, r + 2, 5.2f), RING(i + 1, r + 2, 5.2f), RING(i + 1, r, 5.2f), RING(i, r, 5.2f), V(0, 1, 0), mat(27, 0x3EDF, id + 1));
        float q0 = r, y0 = 5.2f; for (int j = 1; j <= 3; j++) { float t = j * PI / 6, q1 = r - 5 * (1 - cosf(t)), y1 = 5.2f - 5 * sinf(t); m_quad(RING(i, q0, y0), RING(i + 1, q0, y0), RING(i + 1, q1, y1), RING(i, q1, y1), in, mat(si[i] > 0 ? 26 - j * 2 : 5 + j * 4, 0x7F0B, id + 2)); q0 = q1; y0 = y1; }
        m_quad(RING(i, r - 5, .2f), RING(i + 1, r - 5, .2f), V(x, .2f, z), V(x, .2f, z), V(0, 1, 0), mat(17, 0x7F0B, id + 2));
        coping(RING(i, r, 5.25f), RING(i + 1, r, 5.25f), E_COPING, .13f);
    }
}
void prop_place(int i, int kind, float x, float y, float z, float yaw) {
    Prop *p = &props[i]; float q = floorf(yaw / (PI / 2) + .5f) * (PI / 2); bool ax = absf(sinf(q)) > .5f; float s = ax ? (sinf(q) > 0 ? 1 : -1) : (cosf(q) > 0 ? 1 : -1);
    *p = (Prop){kind, x, y, z, q, p->shape, p->edge}; Shape *S = &shapes[p->shape]; Edge *E = &edges[p->edge]; S->on = E->on = 0; near_p.x = 1e9f;
    if (kind == P_PLANK) { float k = s * 1.7f / 5; *S = (Shape){.type = S_RAMP, .on = 1, .x = x, .y = y + .85f, .z = z, .hx = ax ? 2.5f : 1.3f, .hz = ax ? 1.3f : 2.5f, .hy = 1 / vsqrt(1 + k * k), .a = ax ? k : 0, .b = ax ? 0 : k, .r = 2.6f}; }
    if (kind == P_BARRIER) { *S = (Shape){.type = S_BOX, .on = 1, .x = x, .y = y + .6f, .z = z, .hx = ax ? 3 : .2f, .hz = ax ? .2f : 3, .hy = .6f, .r = 3}; *E = (Edge){V(x - (ax ? 3 : 0), y + 1.25f, z - (ax ? 0 : 3)), V(x + (ax ? 3 : 0), y + 1.25f, z + (ax ? 0 : 3)), E_RAIL, 0, 1}; }
}

// ---------------------------------------------------------------- the district
static bool inside(float x, float z, Rect r, float p) { return x > r.x0 - p && x < r.x1 + p && z > r.z0 - p && z < r.z1 + p; }
static void ground(void) {
    for (int k = -4; k < 64; k++) {
        float z = k * 10, z1 = z + 10; bool bend = z >= 430; if (!bend) { if (k & 1) continue; z1 = z + 20; }
        float a = cut_x(z), b = cut_x(z1); int j = (k / 2) & 1;
#define SLAB(d0, d1, e0, e1, y, m) m_quad(V(d0, y, z), V(d1, y, z), V(e1, y, z1), V(e0, y, z1), V(0, 1, 0), m)
        for (int s = -1; s <= 1; s += 2) {
            Mat road = mat(2, 0x58A8, 1), kerb = mat(7, 0x4E5F, 2);
            float low = (s > 0 ? z1 > SQUARE.z0 && z < SQUARE.z1 : z1 > TANKS.z0 && z < TANKS.z1) ? -.2f : 0; SLAB(a + s * 25, a + s * 90, b + s * 25, b + s * 90, low, road); SLAB(a + s * 90, a + s * 230, b + s * 90, b + s * 230, low, road);
            SLAB(a + s * 16, a + s * 25, b + s * 16, b + s * 25, .02f, kerb);
            if (z < PIPE_END) continue;
            SLAB(a + s * .5f, a + s * CUT_F, b + s * .5f, b + s * CUT_F, -CUT_R, mat(j ? 9 : 8, j ? 0x5EC6 : 0x6B07, 32 + j));
            static const uint8_t R_[6] = {11, 13, 16, 19, 23, 27}, L_[6] = {8, 7, 5, 4, 3, 2};
            for (int i = 0; i < 6; i++) { float p = i * PI / 12, q = p + PI / 12, x0 = CUT_F + CUT_R * sinf(p), x1 = CUT_F + CUT_R * sinf(q), y0 = -CUT_R * cosf(p), y1 = -CUT_R * cosf(q);
                m_quad(V(a + s * x0, y0, z), V(a + s * x1, y1, z), V(b + s * x1, y1, z1), V(b + s * x0, y0, z1), V(-s, 1, 0), mat(s > 0 ? R_[i] : L_[i], s > 0 ? 0x7307 : 0x5685, 32 + j)); }
            coping(V(a + s * CUT_LIP, .06f, z), V(b + s * CUT_LIP, .06f, z1), E_COPING, .17f);
        }
        // the road: a broken line down the middle, and a pale kerb stone
        for (int s = -1; s <= 1; s += 2) { m_quad(V(a + s * 25.35f, .03f, z), V(a + s * 25, .03f, z), V(b + s * 25, .03f, z1), V(b + s * 25.35f, .03f, z1), V(0, 1, 0), mat(26, 0x6B7F, 1)); if (!bend) for (int q = 0; q < 2; q++) { float m = a + s * 30.6f, y = z + q * 10; if (s > 0 ? y > SQUARE.z0 - 6 && y < SQUARE.z1 : y > TANKS.z0 - 6 && y < TANKS.z1) if (absf(m) > 36) continue; m_quad(V(m - .2f, .03f, y), V(m + .2f, .03f, y), V(m + .2f, .03f, y + 4), V(m - .2f, .03f, y + 4), V(0, 1, 0), mat(24, 0x37FF, 1)); } }
        // a pavement along the shops, crossings by the bridges, and streaks where the road is wet
        for (int s = -1; s <= 1; s += 2) { bool open = s > 0 ? z1 > SQUARE.z0 && z < SQUARE.z1 : z1 > TANKS.z0 && z < TANKS.z1; if (z < 60) continue; if (!open) { SLAB(a + s * 36.4f, a + s * 42, b + s * 36.4f, b + s * 42, .025f, mat(7, 0x4E5F, 2)); SLAB(a + s * 36.1f, a + s * 36.4f, b + s * 36.1f, b + s * 36.4f, .035f, mat(26, 0x6B7F, 1)); }
            for (int q = 0; q < 5; q++) { float u = hashf(k, q * 2 + s, 81), v = hashf(k, q * 2 + s, 82), x = 25.8f + u * 9.6f, l = .7f + v * 1.8f, zz = z + 2 + hashf(k, q * 2 + s, 83) * (z1 - z - 5), xs = a + (b - a) * (zz - z) / (z1 - z) + s * x; if (!open || x < 32) m_quad(V(xs, .03f, zz), V(xs + .16f, .03f, zz), V(xs + .16f, .03f, zz + l), V(xs, .03f, zz + l), V(0, 1, 0), mat(q ? 9 : 17, 0x7E0A, 1)); } }
        if (z >= PIPE_END) SLAB(a - .5f, a + .5f, b - .5f, b + .5f, -CUT_R + .01f, mat(1, 0x0971, 3));
    }
}
static void pipe_part(void) {
    enum { N = 16 }; float cy = PIPE_R - CUT_R;
#define PP(i, q, z) V(sinf((i) * 2 * PI / N + PI / N) * (q), cy - cosf((i) * 2 * PI / N + PI / N) * (q), z)
    for (int k = 0; k < 4; k++) for (int i = 0; i < N; i++) { vec a = PP(i, PIPE_R + .2f, -34 + k * 26), b = PP(i + 1, PIPE_R + .2f, -34 + k * 26), c = PP(i + 1, PIPE_R + .2f, -8 + k * 26), d = PP(i, PIPE_R + .2f, -8 + k * 26); vec in = V(-(a.x + b.x), 2 * cy - a.y - b.y, 0); static const uint8_t T[16] = {20, 23, 24, 18, 10, 6, 4, 2, 1, 2, 3, 4, 6, 8, 12, 16}; m_quad(a, b, c, d, in, mat(T[i], k & 1 ? 0x5EC6 : 0x7307, 34 + (k & 1))); }
    for (int i = 0; i < N; i++) { vec a = PP(i, PIPE_R, PIPE_END + .1f), b = PP(i + 1, PIPE_R, PIPE_END + .1f), c = PP(i + 1, PIPE_R + 1.4f, PIPE_END + .1f), d = PP(i, PIPE_R + 1.4f, PIPE_END + .1f); if (c.y < -6) c.y = -6; if (d.y < -6) d.y = -6; m_quad(a, b, c, d, V(0, 0, 1), mat(31, 0x02DF, 44)); }
    for (int s = -1; s <= 1; s += 2) { m_quad(V(s * 11.9f, -6, PIPE_END), V(s * 40, -6, PIPE_END), V(s * 40, 22, PIPE_END), V(s * 11.9f, 22, PIPE_END), V(0, 0, 1), mat(1, 0x5049, 4)); block(s * 26, 18, 14, 52, -6, 22); m_quad(V(s * 40, 0, -40), V(s * 40, 0, PIPE_END), V(s * 40, 22, PIPE_END), V(s * 40, 22, -40), V(s, 0, 0), mat(3, 0x5049, 5)); }
    m_quad(V(-12, 17.2f, PIPE_END), V(12, 17.2f, PIPE_END), V(12, 22, PIPE_END), V(-12, 22, PIPE_END), V(0, 0, 1), mat(1, 0x5049, 4)); m_quad(V(-40, 22, -40), V(40, 22, -40), V(40, 22, PIPE_END), V(-40, 22, PIPE_END), V(0, 1, 0), mat(7, 0x5049, 6));
    m_quad(V(-12, -6, -33.8f), V(12, -6, -33.8f), V(12, 17, -33.8f), V(-12, 17, -33.8f), V(0, 0, 1), mat(1, 0x2C0A, 7)); m_bar(V(-40, 22, PIPE_END), V(40, 22, PIPE_END), .3f, M_EDGE);
}
static void bridges(void) {                                              // flush with the street, so the banks run straight past
    for (int i = 0; i < 3; i++) { float z = bridge_z[i], a = cut_x(z), y = .05f, L = CUT_LIP;
        for (int s = -1; s <= 1; s += 2) for (int j = 0; j < 5; j++) { float x = a + s * (26.4f + j * 2); m_quad(V(x, .034f, z - 2.2f), V(x + 1.1f, .034f, z - 2.2f), V(x + 1.1f, .034f, z + 2.2f), V(x, .034f, z + 2.2f), V(0, 1, 0), mat(28, 0x7FFF, 1)); }
        shape(S_BOX, a, -.45f, z, L, .5f, BRIDGE_W); m_quad(V(a - L, y, z - BRIDGE_W), V(a + L, y, z - BRIDGE_W), V(a + L, y, z + BRIDGE_W), V(a - L, y, z + BRIDGE_W), V(0, 1, 0), mat(4, 0x4508, 8)); m_quad(V(a - L, -1, z - BRIDGE_W), V(a + L, -1, z - BRIDGE_W), V(a + L, -1, z + BRIDGE_W), V(a - L, -1, z + BRIDGE_W), V(0, -1, 0), mat(0, 0x2C0A, 9));
        for (int s = -1; s <= 1; s += 2) m_bar(V(a + s * 15.86f, -1.03f, z - BRIDGE_W), V(a + s * 15.86f, -1.03f, z + BRIDGE_W), .05f, M_EDGE);
        for (int s = -1; s <= 1; s++) m_bar(V(a - L, y + .02f, z + s * .1f + s * 4), V(a + L, y + .02f, z + s * .1f + s * 4), .05f, M_EDGE);
        for (int e = -1; e <= 1; e += 2) { solid_box(a, z + e * BRIDGE_W, L - .8f, .3f, -1, 1.1f, mat(1, 0x0971, 10), mat(20, 0x3EDF, 37)); coping(V(a - L + .8f, 1.15f, z + e * BRIDGE_W), V(a + L - .8f, 1.15f, z + e * BRIDGE_W), E_LEDGE, .17f); } }
}
static void square(void) {
    const Rect *r = &SQUARE; m_quad(V(r->x0, .02f, r->z0), V(r->x1, .02f, r->z0), V(r->x1, .02f, 204), V(r->x0, .02f, 204), V(0, 1, 0), mat(7, 0x5EFF, 39)); m_quad(V(r->x0, .02f, 204), V(r->x1, .02f, 204), V(r->x1, .02f, r->z1), V(r->x0, .02f, r->z1), V(0, 1, 0), mat(7, 0x5EFF, 39));
    ledge(46, 178, 1.2f, 11, 0, 1.2f, 12); ledge(56, 206, 3, 7, 0, .8f, 14); ledge(47, 228, 1.2f, 9, 0, 1.2f, 12); ledge(62, 244, 8, 1.2f, 0, 1, 14);
    // the steps: four terraces with a bank up one side and a rail down the other
    for (int i = 0; i < 4; i++) { float w = 20 - i * 1.7f, y = .8f * (i + 1); ledge(90, 172, w, w * .62f, i ? y - .8f : 0, .8f, i & 1 ? 12 : 14); }
    ramp(66.5f, 172, 7, 4, 0, 3.2f, 0, mat(25, 0x3EDF, 40), 11); ramp(74.6f, 172, 1.2f, 4, 3.2f, 3.2f, 0, mat(25, 0x3EDF, 40), 11);
    rail(V(90, 4.7f, 180), V(90, 1.6f, 192), 3.2f, 0); rail(V(66, 1.4f, 190), V(66, 1.4f, 206), 0, 0);
    quarter(80, 224, 15, -1, 5, 42); quarter(96, 224, 15, 1, 5, 42); { Shape *s = shape(S_PYRAMID, 56, 0, 226, 5, 1.4f, 5); s->a = 2; s->b = 1 / vsqrt(5); s->r = 6; vec T[4], B[4]; for (int i = 0; i < 4; i++) { float sx = i == 0 || i == 3 ? -1 : 1, sz = i < 2 ? -1 : 1; B[i] = V(56 + sx * 5, .05f, 226 + sz * 5); T[i] = V(56 + sx * 2.2f, 1.4f, 226 + sz * 2.2f); } m_quad(T[0], T[1], T[2], T[3], V(0, 1, 0), mat(24, 0x3EDF, 41)); static const uint8_t t[4] = {8, 20, 24, 6}; static const int8_t N[4][2] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}}; for (int i = 0; i < 4; i++) m_quad(B[i], B[(i + 1) & 3], T[(i + 1) & 3], T[i], V(N[i][0], 1, N[i][1]), mat(t[i], 0x3A9F, 41)); }
}
static void tanks(void) {
    const Rect *r = &TANKS; m_quad(V(r->x0, .02f, r->z0), V(r->x1, .02f, r->z0), V(r->x1, .02f, r->z1), V(r->x0, .02f, r->z1), V(0, 1, 0), mat(7, 0x6A6C, 39));
    bowl(-62, 342, 13, 42); bowl(-96, 366, 15, 42); bowl(-60, 392, 14, 42);
    ramp(-41, 342, 6.2f, 4, 5.2f, 0, 0, mat(25, 0x3EDF, 40), 11); ramp(-62, 366, 4, 11.5f, 5.2f, 5.2f, 1, mat(26, 0x3EDF, 40), 11); ramp(-79, 356, 5.5f, 4, 5.2f, 5.2f, 0, mat(26, 0x3EDF, 40), 11);
    rail(V(-62, 6.6f, 357), V(-62, 6.6f, 375), 5.2f, 5.2f); ledge(-44, 414, 1.2f, 8, 0, 1.1f, 12);
}
static void span(void) {
    float z = 572, a = cut_x(z); for (int s = -1; s <= 1; s += 2) { for (int e = -1; e <= 1; e += 2) solid_box(a + s * 46, z + e * 7, 3, 3, 0, 74, mat(3, 0x3D7F, 16), mat(10, 0x3D7F, 17)); m_box(a + s * 46, z, 4, 8, 66, 72, mat(6, 0x3D7F, 18), mat(10, 0x3D7F, 17)); m_box(a + s * 46, z, 4, 8, 34, 38, mat(6, 0x3D7F, 18), mat(10, 0x3D7F, 17)); }
    m_box(a, z, 110, 8, 27, 31, mat(3, 0x2D3F, 19), mat(9, 0x2D3F, 20)); shape(S_BOX, a, 29, z, 110, 2, 8); m_bar(V(a - 110, 31.2f, z - 8), V(a + 110, 31.2f, z - 8), .3f, M_EDGE);
    for (int i = -8; i < 8; i++) { float u = i * 46 / 8.f, v = u + 46 / 8.f, h = 33 + 38 * (u / 46) * (u / 46), k = 33 + 38 * (v / 46) * (v / 46); m_bar(V(a + u, h, z - 8), V(a + v, k, z - 8), .5f, M_EDGE); m_bar(V(a + u, 31, z - 8), V(a + u, h, z - 8), .16f, M_EDGE); }
}
static void city(void) {
    for (int j = 0; j < 15; j++) for (int s = -1; s <= 1; s += 2) for (int r = 0; r < 3; r++) {
        float z = 20 + j * 40, x = cut_x(z) + s * (58 + r * 48), hx = r ? 20 : 17, hz = 17.5f, h = 18 + hashf(j, r * 2 + s, 9) * (14 + r * 16) - (z > 470 ? 6 : 0); bool skip = inside(x, z, SQUARE, 18) || inside(x, z, TANKS, 18) || (z < 90 && r == 0);
        for (int b = 0; b < 3; b++) if (absf(z - bridge_z[b]) < 16) skip = true; if (absf(z - 572) < 16 || absf(x) + hx > 188) skip = true;
        if (skip) continue;
        int st = (int)(hashf(j, r + s * 7, 3) * 3), id = 20 + (j * 2 + r + (s > 0)) % 4; static const uint16_t C[7] = {0x4D1F, 0x6B06, 0x1F1F, 0x6D2C, 0x2A7F, 0x7E68, 0x1F0D}; uint16_t col = C[(int)(hashf(j, r * 3 + s, 5) * 6.99f)];
        towers[n_tower++] = (Tower){x, z, hx, hz, h, st}; block(x, z, hx, hz, 0, h); m_tower(x, z, hx, hz, h, st, col, id, r, -s);
        if (st == 1 && r < 2) { m_box(x, z, hx * .55f, hz * .55f, h, h + 6, mat(3, col, 24), mat(8, col, 25)); block(x, z, hx * .55f, hz * .55f, h, h + 6); }
        if (st == 2) { m_post(x + 6, z + 5, .5f, h, h + 3, mat(1, 0x0971, 26)); m_box(x + 6, z + 5, 2, 2, h + 3, h + 7, mat(5, 0x0A5F, 26), mat(9, 0x0A5F, 26)); }
    }
}
static void furniture(void) {
    for (int z = 90; z < 560; z += 40) for (int s = -1; s <= 1; s += 2) { float x = cut_x(z) + s * 24.2f; m_post(x, z, .16f, 0, 9.4f, mat(1, 0x0C42, 27)); m_box(x - s * 1.4f, z, 1.4f, .2f, 9.3f, 9.6f, mat(1, 0x0C42, 27), mat(1, 0x0C42, 27)); m_box(x - s * 2.6f, z, .5f, .5f, 8.9f, 9.3f, mat(31, 0x37FF, 45), mat(31, 0x37FF, 45)); block(x, z, .2f, .2f, 0, 8);
        for (int k = 0; k < 2; k++) { float R = k ? 3.1f : 5.2f, X = x + s * 2.4f, y = k ? .15f : .09f; if (s > 0 ? z > SQUARE.z0 - 6 && z < SQUARE.z1 : z > TANKS.z0 - 6 && z < TANKS.z1) continue; for (int i = 0; i < 8; i += 2) { vec q[3]; for (int j = 0; j < 3; j++) { float t = (i + j) * PI / 4; q[j] = V(X + sinf(t) * R * .8f, y, z + cosf(t) * R); } m_quad(V(X, y, z), q[0], q[1], q[2], V(0, 1, 0), mat(k ? 21 : 11, k ? 0x4F3F : 0x5210, 1)); } } }
    ledge(-20.5f, 190, .9f, 11, 0, 1.2f, 12); ledge(20.5f, 340, .9f, 9, 0, 1.2f, 12); ledge(-20.5f, 250, .9f, 6, 0, .8f, 14); ledge(20.5f, 222, .9f, 8, 0, .8f, 14); ledge(20.5f, 490, .9f, 6, 0, 1, 12);
    rail(V(-19.5f, 1.4f, 140), V(-19.5f, 1.4f, 158), 0, 0); rail(V(19.5f, 1.4f, 384), V(19.5f, 1.4f, 404), 0, 0);
    // things left in the canal
    for (int i = 0; i < 3; i++) { static const float at[3] = {214, 356, 480}; float x = cut_x(at[i]), z = at[i]; Shape *s = shape(S_PYRAMID, x, -CUT_R, z, 6, 1.7f, 8); s->a = 2; s->b = 1 / vsqrt(5); s->r = 9; vec T[4], B[4]; for (int k = 0; k < 4; k++) { float sx = k == 0 || k == 3 ? -1 : 1, sz = k < 2 ? -1 : 1; B[k] = V(x + sx * 6, -CUT_R + .02f, z + sz * 8); T[k] = V(x + sx * 2.6f, -CUT_R + 1.7f, z + sz * 4.6f); } static const uint8_t t[4] = {7, 22, 26, 5}; m_quad(T[0], T[1], T[2], T[3], V(0, 1, 0), mat(25, 0x5FBF, 41)); static const int8_t N[4][2] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}}; for (int k = 0; k < 4; k++) m_quad(B[k], B[(k + 1) & 3], T[(k + 1) & 3], T[k], V(N[k][0], 1, N[k][1]), mat(t[k], 0x4B7F, 41)); }
    ledge(0, 158, .8f, 9, -CUT_R, 1, 12); rail(V(-4, -4.6f, 244), V(-4, -4.6f, 262), -CUT_R, -CUT_R); ledge(3, 322, .8f, 8, -CUT_R, 1, 12); rail(V(3, -4.6f, 400), V(3, -4.6f, 420), -CUT_R, -CUT_R);
    // parked cars: roofs you can stand on
    static const float car[8][3] = {{34, 128, 0}, {-34, 150, 1}, {-34, 232, 2}, {-34, 266, 0}, {34, 322, 2}, {34, 408, 1}, {-30, 470, 0}, {44, 500, 1}};
    for (int i = 0; i < 8; i++) { float x = car[i][0], z = car[i][1]; int k = car[i][2], d = x > 0 ? 1 : -1; m_car_at(x, z, k, d); if (k == 2) { block(x, z, 1.5f, 3.7f, .5f, 1.9f); block(x, z - d * 1.1f, 1.5f, 2.6f, 1.9f, 3.3f); } else { block(x, z, 1.4f, 3.4f, .5f, 1.6f); block(x, z - d * .35f, 1.4f, 1.25f, 1.6f, 2.5f); } }
}
// where one block runs under another, its edge has to stop: keep the longest open part, and any other good piece
static void trim_edges(void) {
    int n = n_edge; for (int i = 0; i < n; i++) {
        Edge e = edges[i]; if (e.kind != E_LEDGE) continue; vec d = vsub(e.b, e.a); int m = (int)(vlen(d) * 2) + 1, open = -1, cut = 0, kept = 0;
        for (int k = 0; k <= m + 1; k++) { bool in = k > m; if (!in) { vec p = vmad(e.a, d, k / (float)m); p.y += .35f; world_near(p); in = world_hit(p).d < -.12f; } if (in) cut++; if (!in && open < 0) open = k; if (in && open >= 0) { if (open > 0 || k <= m) { float a = open / (float)m, b = (k - 1) / (float)m; if ((b - a) * m > 4) { Edge q = e; q.a = vmad(e.a, d, a); q.b = vmad(e.a, d, b); if (!kept++) edges[i] = q; else if (n_edge < MAX_EDGE - N_PROP) edges[n_edge++] = q; } } open = -1; } }
        if (cut > 1 && !kept) edges[i].on = 0;
    }
}
void world_build(QuadSink sink) { sin_init();
    m_sink(sink); n_shape = n_edge = n_tower = 0;
    ground(); pipe_part(); bridges(); square(); tanks(); span(); city(); furniture(); trim_edges();
    for (int i = 0; i < N_PROP; i++) { Shape *s = shape(S_BOX, 0, -99, 0, .1f, .1f, .1f); s->on = 0; Edge *e = edge(V(0, -99, 0), V(1, -99, 0), E_RAIL); e->on = 0; props[i] = (Prop){P_NONE, 0, 0, 0, 0, s - shapes, e - edges}; }
    n_edge_fixed = n_edge;
}
