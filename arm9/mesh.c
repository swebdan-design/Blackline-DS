#include "mesh.h"
#include "nj.h"
static QuadSink sink_;
void m_sink(QuadSink s) { sink_ = s; }
static inline int fix(float v) { return (int)(v * 16 + (v < 0 ? -.5f : .5f)); }
static uint16_t shade(uint16_t c, vec n) {                              // Loud is flat colour with three steps of light
    int k = n.y > .5f ? 32 : n.x > .4f ? 27 : n.z > .4f ? 20 : n.y < -.5f ? 14 : 23;
    return ((c & 31) * k >> 5) | ((c >> 5 & 31) * k >> 5) << 5 | ((c >> 10 & 31) * k >> 5) << 10;
}
static void put(vec a, vec b, vec c, vec d, vec out, Mat m, const int8_t uv[4][2]) {
    if (!sink_) return;
    vec n = cross(vsub(c, a), vsub(d, b)); if (dot(n, n) < 1e-7f) return; n = vnorm(n); bool turn = dot(n, out) < 0; if (turn) n = vmul(n, -1);
    Quad q = {.ink = m.ink, .tex = m.tex, .id = m.id, .loud = shade(m.loud, n)}; const vec *p[4] = {&a, turn ? &d : &b, &c, turn ? &b : &d}; static const uint8_t K[2][4] = {{0, 1, 2, 3}, {0, 3, 2, 1}};
    for (int i = 0; i < 4; i++) { q.v[i][0] = fix(p[i]->x); q.v[i][1] = fix(p[i]->y); q.v[i][2] = fix(p[i]->z); if (uv) { q.uv[i][0] = uv[K[turn][i]][0]; q.uv[i][1] = uv[K[turn][i]][1]; } }
    sink_(&q);
}
void m_quad(vec a, vec b, vec c, vec d, vec out, Mat m) { put(a, b, c, d, out, m, 0); }
void m_box(float x, float z, float hx, float hz, float y0, float y1, Mat side, Mat top) {
    for (int s = -1; s <= 1; s += 2) {
        Mat l = side; l.ink = side.ink > 24 ? side.ink : side.ink + (s > 0 ? 3 : 0);
        m_quad(V(x + s * hx, y0, z - hz), V(x + s * hx, y0, z + hz), V(x + s * hx, y1, z + hz), V(x + s * hx, y1, z - hz), V(s, 0, 0), l);
        m_quad(V(x - hx, y0, z + s * hz), V(x + hx, y0, z + s * hz), V(x + hx, y1, z + s * hz), V(x - hx, y1, z + s * hz), V(0, 0, s), side);
    }
    m_quad(V(x - hx, y1, z - hz), V(x + hx, y1, z - hz), V(x + hx, y1, z + hz), V(x - hx, y1, z + hz), V(0, 1, 0), top);
}
void m_post(float x, float z, float r, float y0, float y1, Mat m) {
    for (int s = -1; s <= 1; s += 2) { m_quad(V(x + s * r, y0, z - r), V(x + s * r, y0, z + r), V(x + s * r, y1, z + r), V(x + s * r, y1, z - r), V(s, 0, 0), m); m_quad(V(x - r, y0, z + s * r), V(x + r, y0, z + s * r), V(x + r, y1, z + s * r), V(x - r, y1, z + s * r), V(0, 0, s), m); }
}
void m_bar(vec a, vec b, float r, Mat m) {                              // a thick line: top and two sides
    vec d = vnorm(vsub(b, a)), s = vmul(vnorm(absf(d.y) > .9f ? V(1, 0, 0) : cross(V(0, 1, 0), d)), r), u = vmul(cross(d, s), absf(d.y) > .9f ? 1 : 1);
    vec A = vadd(a, s), B = vsub(a, s), C = vsub(b, s), D = vadd(b, s);
    m_quad(vadd(A, u), vadd(B, u), vadd(C, u), vadd(D, u), u, m); m_quad(vadd(A, u), vsub(A, u), vsub(D, u), vadd(D, u), s, m); m_quad(vadd(B, u), vsub(B, u), vsub(C, u), vadd(C, u), vmul(s, -1), m);
}
void m_tower(float x, float z, float hx, float hz, float h, int style, uint16_t col, int id, int row, int face) {
    // Nightjar's walls have .9 of a dot to the unit, and uv counts in eights
    int U = (int)(hx * 2 * .1125f + .5f), W = (int)(hz * 2 * .1125f + .5f), T = (int)(h * .1125f + .5f); Mat m = {8, id, TX_WALL0 + style, col}; float b = row ? 0 : 7.9f; int Tb = row ? 0 : 1;
    for (int s = -1; s <= 1; s += 2) {
        int8_t a[4][2] = {{0, -Tb}, {W, -Tb}, {W, -T}, {0, -T}}, c[4][2] = {{0, -Tb}, {U, -Tb}, {U, -T}, {0, -T}}; if (row < 2 || s == face)
        put(V(x + s * hx, b, z - hz), V(x + s * hx, b, z + hz), V(x + s * hx, h, z + hz), V(x + s * hx, h, z - hz), V(s, 0, 0), m, a); Mat e = m; e.id = id < 24 ? (id - 19) % 4 + 20 : id;
        if (s < 0 || row == 0) put(V(x - hx, b, z + s * hz), V(x + hx, b, z + s * hz), V(x + hx, h, z + s * hz), V(x - hx, h, z + s * hz), V(0, 0, s), e, c);
    }
    m_quad(V(x - hx, h, z - hz), V(x + hx, h, z - hz), V(x + hx, h, z + hz), V(x - hx, h, z + hz), V(0, 1, 0), mat(3, col, 0));
    if (row) return;
    // the shopfront: nine units a window, a pale band over the glass, and a blind over the pavement
    int8_t S = (int8_t)(hz * 2 * .889f + .5f), S2 = (int8_t)(hx * 2 * .889f + .5f); int8_t f[4][2] = {{0, 8}, {S, 8}, {S, 0}, {0, 0}}, f2[4][2] = {{0, 8}, {S2, 8}, {S2, 0}, {0, 0}}; Mat p = {31, 25, TX_SHOP, 0x7FFF}, aw = mat(30, 0x2A7F, 47), un = mat(0, 0x1C0A, 26);
    float X = x + face * (hx + .15f); put(V(X, 0, z - hz), V(X, 0, z + hz), V(X, 8, z + hz), V(X, 8, z - hz), V(face, 0, 0), p, f);
    for (int s = -1; s <= 1; s += 2) put(V(x - hx, 0, z + s * hz), V(x + hx, 0, z + s * hz), V(x + hx, 8, z + s * hz), V(x - hx, 8, z + s * hz), V(0, 0, s), p, f2);
    if (hashf((int)x, (int)z, 24) < .6f) { m_quad(V(X, 6.8f, z - hz), V(X, 6.8f, z + hz), V(X + face * 2, 5.7f, z + hz), V(X + face * 2, 5.7f, z - hz), V(face, 1, 0), aw); m_quad(V(X + face * 2, 5.7f, z - hz), V(X + face * 2, 5.7f, z + hz), V(X + face * 2, 5.2f, z + hz), V(X + face * 2, 5.2f, z - hz), V(face, 0, 0), un); }
    static int turn_; int n = turn_++ % 7; int8_t g[4][2] = {{(int8_t)(n * 2), 8}, {(int8_t)(n * 2 + 2), 8}, {(int8_t)(n * 2 + 2), 0}, {(int8_t)(n * 2), 0}}; Mat sg = {31, 27, TX_SIGN, 0x7FFF};
    float zs = z + hz * (hashf((int)x, (int)z, 25) - .5f), x0 = X, x1 = X + face * 3.4f; put(V(minf(x0, x1), 9, zs), V(maxf(x0, x1), 9, zs), V(maxf(x0, x1), 22.6f, zs), V(minf(x0, x1), 22.6f, zs), V(0, 0, -1), sg, g);
}
// cut-out sides, a lofted roofline, nose and tail
void m_car_at(float x, float z, int kind, int dir) {
    const CarShape *c = &car_shape[kind]; float W = c->W / 32.f, L = c->L / 32.f, H = c->H / 32.f, y = .35f; int id = 28 + kind; static const int8_t u[4][2] = {{0, 4}, {8, 4}, {8, 0}, {0, 0}}; Mat s = {31, id, TX_CAR + kind * 2, 0x7FFF}, e = s; e.tex++;
    for (int k = -1; k <= 1; k += 2) { put(V(x + k * W, y, z - dir * L), V(x + k * W, y, z + dir * L), V(x + k * W, y + H, z + dir * L), V(x + k * W, y + H, z - dir * L), V(k, 0, 0), s, u); int8_t v = k > 0 ? 0 : 4; float h = c->p[k > 0 ? 5 : 0][1] / 32.f, Z = z + dir * k * L; int8_t n[4][2] = {{0, (int8_t)(v + 4)}, {4, (int8_t)(v + 4)}, {4, v}, {0, v}}; put(V(x - W, y, Z), V(x + W, y, Z), V(x + W, y + h, Z), V(x - W, y + h, Z), V(0, 0, dir * k), e, n); }
    static const uint8_t tone[3][5] = {{28, 2, 31, 2, 29}, {12, 2, 15, 2, 13}, {21, 28, 25, 2, 29}}; static const uint16_t lc[3] = {0x03DF, 0x7E8A, 0x5FFF};
    for (int i = 0; i < 5; i++) { float za = z + dir * c->p[i][0] / 32.f, zb = z + dir * c->p[i + 1][0] / 32.f, ya = y + c->p[i][1] / 32.f, yb = y + c->p[i + 1][1] / 32.f; m_quad(V(x - W, ya, za), V(x + W, ya, za), V(x + W, yb, zb), V(x - W, yb, zb), V(0, 1, dir * (yb < ya ? .3f : -.3f)), mat(tone[kind][i], tone[kind][i] < 3 ? 0x5CC8 : lc[kind], id)); }
}
void m_model(const MQuad *q, int n, vec at, float k, const Mat *main) {
    for (; n--; q++) { vec v[4]; for (int i = 0; i < 4; i++) v[i] = V(at.x + q->v[i][0] * k / 128, at.y + q->v[i][1] * k / 128, at.z + q->v[i][2] * k / 128); m_quad(v[0], v[1], v[2], v[3], V(q->n[0], q->n[1], q->n[2]), q->id || !main ? mat(q->ink, q->loud, q->id) : *main); }
}
