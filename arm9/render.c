// The picture. The 3D chip draws the city in greys with its own outlines, the finished frame is captured to video memory,
// and the processor turns it into two inks. When Loud, the chip's colours go straight to the screen.
#include "gfx.h"
#include "draw.h"
#include <stdlib.h>
#include <string.h>
#define FOCAL 165.f
int st_polys, st_verts, far_view = 230; bool full_colour, colour; vec eye_r, eye_u, eye_f; static vec eye;

// ---------------------------------------------------------------- textures: four colours each, painted here at start-up
typedef struct { uint8_t sw, sh; bool clear; uint16_t ink[4], loud[4]; } Tex;     // size 8 << s
#define G(v) ((v) * 0x421)
static const Tex tex[TX_ALL] = {
    [TX_WALL0] = {3, 3, 0, {G(0), G(5), G(31), G(4)}, {0x7FFF, G(17), 0x4BFF, G(24)}},
    [TX_WALL1] = {3, 3, 0, {G(0), G(4), G(30), G(5)}, {0x7FFF, G(19), 0x4BFF, G(22)}},
    [TX_WALL2] = {3, 3, 0, {G(0), G(4), G(29), G(5)}, {0x7FFF, G(15), 0x4BFF, G(26)}},
    [TX_SHOP] = {3, 3, 0, {G(1), G(31), G(10), G(20)}, {0x3C46, 0x4BFF, 0x2A7F, 0x6B06}},
    [TX_SIGN] = {3, 4, 0, {G(0), G(31), G(10), G(31)}, {0x3C46, 0x4BFF, 0x421F, 0x7FFF}},
    [TX_FOLK] = {4, 3, 1, {0, G(0), G(31), G(12)}, {0, 0x3C46, 0x37FF, 0x421F}},
    [TX_MOON] = {3, 3, 1, {0, G(30), G(19), G(30)}, {0, 0x47FF, 0x1E9F, 0x7FFF}},
    [TX_TAG] = {5, 2, 1, {0, G(31), G(0), G(31)}, {0, 0x7FFF, 0x421F, 0x03FF}}};
static uint32_t tex_word[TX_ALL]; static uint16_t pal_at[TX_ALL][2];
static uint8_t paint[256 * 64];
static void person(int x, int k, bool brolly) {                          // 32 by 64, feet at the bottom
    int s = k ? 5 : 0; d_line(x + 15, 40, x + 13 - s, 61, 1, 5); d_line(x + 17, 40, x + 19 + s, 61, 1, 5); d_rect(x + 10 - s, 61, 6, 2, 2); d_rect(x + 17 + s, 61, 6, 2, 2); static const float coat[6][2] = {{11, 20}, {21, 20}, {23, 30}, {23, 46}, {9, 46}, {9, 30}}; float c[6][2]; for (int i = 0; i < 6; i++) { c[i][0] = coat[i][0] + x; c[i][1] = coat[i][1]; } d_poly(c, 6, 1);
    d_line(x + 10, 23, x + 7 + s / 2, 37, 1, 4); d_line(x + 22, 23, x + 25 - s / 2, 37, 1, 4); d_circ(x + 16, 14, 4, 3); d_rect(x + 11, 9, 11, 3, 1); d_rect(x + 13, 5, 7, 5, 1); d_rect(x + 13, 9, 7, 1, 2); d_rect(x + 14, 19, 5, 2, 2);
    if (brolly) { d_line(x + 24, 36, x + 24, 4, 1, 1); static const float u[5][2] = {{4, 9}, {10, 2}, {17, 0}, {25, 2}, {31, 9}}; float q[5][2]; for (int i = 0; i < 5; i++) { q[i][0] = u[i][0] + x; q[i][1] = u[i][1]; } d_poly(q, 5, 1); d_line(x + 4, 9, x + 30, 9, 2, 1); }
}
static void textures(void) {
    uint32_t at = 0; uint16_t p = 0; vramSetBankA(VRAM_A_LCD); vramSetBankF(VRAM_F_LCD); uint16_t *vp = VRAM_F;
    for (int t = 1; t < TX_ALL; t++) {
        const Tex *x = &tex[t]; int w = 8 << x->sw, h = 8 << x->sh; pad = (Pad){paint, w, h}; d_clear(0);
        if (t == TX_WALL0) for (int j = 0; j < 4; j++) { d_rect(0, j * 16, 64, 1, 3); for (int i = 0; i < 4; i++) d_rect(i * 16 + 5, j * 16 + 4, 7, 9, hashf(i, j, 1) < .2f ? 2 : 1); }
        if (t == TX_WALL1) for (int i = 0; i < 8; i++) { d_rect(i * 8, 0, 1, 64, 3); for (int j = 0; j < 4; j++) d_rect(i * 8 + 3, j * 16 + 2, 4, 11, hashf(i, j, 2) < .16f ? 2 : 1); }
        if (t == TX_WALL2) for (int j = 0; j < 4; j++) { d_rect(0, j * 16 + 4, 64, 8, 1); for (int i = 0; i < 4; i++) if (hashf(i, j, 3) < .22f) d_rect(i * 16 + 1, j * 16 + 5, 14, 6, 2); d_rect(0, j * 16, 64, 2, 3); }
        if (t == TX_SHOP) { d_rect(0, 14, 64, 40, 1); d_rect(0, 12, 64, 1, 3); for (int i = 0; i < 4; i++) d_rect(i * 20 - 1, 13, 3, 51, 0); d_rect(43, 14, 15, 50, 2); d_rect(46, 18, 9, 30, 1); d_rect(5, 34, 10, 20, 2); d_circ(29, 40, 6, 3); d_rect(24, 48, 11, 6, 0); d_text("OPEN", 4, 3, 1, 1); d_text("LATE", 32, 3, 1, 1); }
        if (t == TX_SIGN) { static const char *const w_[4] = {"HOTEL", "DINER", "BAR", "RECORDS"}; for (int i = 0; i < 4; i++) { d_frame(i * 16, 0, 16, 128, 1); int n = strlen(w_[i]), k = n > 5 ? 17 : 23, y = 64 - n * k / 2 + 3; for (int j = 0; j < n; j++) d_text((char[]){w_[i][j], 0}, i * 16 + 3, y + j * k, 1, 2); } }
        if (t == TX_FOLK) for (int i = 0; i < 4; i++) person(i * 32, i & 1, i > 1);
        if (t == TX_MOON) { d_circ(32, 32, 31, 1); d_circ(20, 22, 7, 2); d_circ(42, 16, 4, 2); d_circ(40, 42, 9, 2); d_circ(19, 45, 3, 2); d_circ(53, 30, 3, 2); d_circ(29, 9, 2, 2); }
        if (t == TX_TAG) { d_deco("Loud", 60, 5, 21, 8, 1, 14); d_deco("Loud", 60, 5, 21, 3, 2, 14); d_deco("Night", 190, 5, 21, 8, 1, 12); d_deco("Night", 190, 5, 21, 3, 2, 12); }
        uint16_t *d = VRAM_A + at / 2; for (int i = 0; i < w * h; i += 8) { int v = 0; for (int k = 0; k < 8; k++) v |= (paint[i + k] & 3) << (k * 2); d[i / 8] = v; }
        tex_word[t] = at >> 3 | 3 << 16 | x->sw << 20 | x->sh << 23 | 2 << 26 | (uint32_t)x->clear << 29; at += w * h / 4;
        for (int k = 0; k < 2; k++) { for (int i = 0; i < 4; i++) vp[p + i] = (k ? x->loud : x->ink)[i]; pal_at[t][k] = p / 4; p += 4; }
    }
    vramSetBankA(VRAM_A_TEXTURE); vramSetBankF(VRAM_F_TEX_PALETTE);
}

// ---------------------------------------------------------------- turning quads into lists the chip reads by itself
static Quad *pool; static int n_pool, cap_pool;
static void collect(const Quad *q) { if (n_pool == cap_pool) { cap_pool = cap_pool ? cap_pool * 2 : 1024; pool = realloc(pool, cap_pool * sizeof *pool); if (!pool) { cap_pool = n_pool = 0; return; } } pool[n_pool++] = *q; }
static uint32_t *dl, dl_n, dl_cap, cmd_at; static int cmd_n;
static void word(uint32_t v) { if (dl_n < dl_cap) dl[dl_n++] = v; }
static void op(int c) { if (!cmd_n) { cmd_at = dl_n; word(0); } dl[cmd_at] |= (uint32_t)c << (cmd_n * 8); cmd_n = (cmd_n + 1) & 3; }
#define OP_COLOR 0x20
#define OP_UV 0x22
#define OP_V16 0x23
#define OP_POLY 0x29
#define OP_TEX 0x2A
#define OP_PAL 0x2B
#define OP_BEGIN 0x40
static int by_look(const void *a, const void *b) { const Quad *p = a, *q = b; return p->tex != q->tex ? p->tex - q->tex : p->id - q->id; }
// scale: how many vertex steps in one step of the quad's own numbers
static uint32_t *compile(const Quad *q, int n, const int o[3], bool loud) {
    dl_cap = 8 + n * 16; dl = malloc(dl_cap * 4); if (!dl) return 0; dl_n = 1; cmd_n = 0; int tx = -1, id = -1;
    for (int i = 0; i < n; i++, q++) {
        if (q->tex != tx || q->id != id) {
            if (q->tex != tx) { op(OP_TEX); word(q->tex ? tex_word[q->tex] : 0); if (q->tex) { op(OP_PAL); word(pal_at[q->tex][loud]); } }
            tx = q->tex; id = q->id; op(OP_POLY); word(POLY_ALPHA(31) | POLY_CULL_FRONT | POLY_ID(id) | POLY_FOG); op(OP_BEGIN); word(GL_QUADS);
        }
        op(OP_COLOR); word(loud ? q->loud : tx ? 0x7FFF : G(q->ink));
        for (int k = 0; k < 4; k++) { if (tx) { op(OP_UV); word((uint16_t)(q->uv[k][0] * 128) | (uint32_t)(uint16_t)(q->uv[k][1] * 128) << 16); } int x = (q->v[k][0] - o[0]) * 16, y = (q->v[k][1] - o[1]) * 16, z = (q->v[k][2] - o[2]) * 16; op(OP_V16); word((uint16_t)x | (uint32_t)(uint16_t)y << 16); word((uint16_t)z); }
    }
    dl[0] = dl_n - 1; uint32_t *r = realloc(dl, dl_n * 4); if (!r) r = dl; DC_FlushRange(r, dl_n * 4); return r;
}
typedef struct { int o[3]; float x, y, z, hx, hz; uint32_t *l[2]; uint16_t n; } Chunk;
#define MAX_CHUNK 140
static Chunk chunk[MAX_CHUNK]; static int n_chunk, n_city;
static int key(const Quad *q) { int x = (q->v[0][0] + q->v[2][0]) / 2, z = (q->v[0][2] + q->v[2][2]) / 2, X = x < -88 * 16 ? 0 : x < -26 * 16 ? 1 : x < 27 * 16 ? 2 : x < 90 * 16 ? 3 : 4; return (z + 640) / 640 * 8 + X; }
static int by_place(const void *a, const void *b) { int k = key(a) - key(b); return k ? k : by_look(a, b); }
static void chunks(void) {
    qsort(pool, n_pool, sizeof *pool, by_place);
    for (int i = 0; i < n_pool;) {
        int k = key(&pool[i]), e = i, lo[3] = {99999, 99999, 99999}, hi[3] = {-99999, -99999, -99999}; for (; e < n_pool && key(&pool[e]) == k; e++) for (int c = 0; c < 4; c++) for (int a = 0; a < 3; a++) { int v = pool[e].v[c][a]; if (v < lo[a]) lo[a] = v; if (v > hi[a]) hi[a] = v; }
        if (n_chunk < MAX_CHUNK) { Chunk *c = &chunk[n_chunk++]; for (int a = 0; a < 3; a++) c->o[a] = (lo[a] + hi[a]) / 2; c->x = c->o[0] / 16.f; c->y = c->o[1] / 16.f; c->z = c->o[2] / 16.f; c->hx = (hi[0] - lo[0]) / 32.f; c->hz = (hi[2] - lo[2]) / 32.f; c->n = e - i; for (int f = 0; f < 2; f++) c->l[f] = compile(pool + i, e - i, c->o, f); }
        i = e;
    }
    n_pool = 0;
}
// just the corners, for parts that are coloured as they are drawn. A quad with an id of its own keeps its own colour
Model model_raw(void) {
    Model m = {0}; for (int L = 0; L < 2; L++) {
        dl_cap = 8 + n_pool * 16; dl = malloc(dl_cap * 4); if (!dl) return m; dl_n = 1; cmd_n = 0; int c = -1;
        for (int i = 0; i < n_pool; i++) { int w = L ? pool[i].loud : G(pool[i].ink); if (pool[i].id && w != c) { op(OP_COLOR); word(c = w); } for (int k = 0; k < 4; k++) { const int16_t *v = pool[i].v[k]; op(OP_V16); word((uint16_t)(v[0] * 16) | (uint32_t)(uint16_t)(v[1] * 16) << 16); word((uint16_t)(v[2] * 16)); } }
        dl[0] = dl_n - 1; DC_FlushRange(dl, dl_n * 4); if (L) m.loud = dl; else m.ink = dl;
    }
    n_pool = 0; return m;
}
// lines on the ground, or the rails they turn into when Loud: drawn with the city, made again only when they change
static void ribbon(vec a, vec b, float w, bool rail, uint16_t c) { vec d = vsub(b, a); float l = vlen(d); if (l < .05f) return; vec s = rail && absf(d.y) > l * .9f ? V(1, 0, 0) : vnorm(V(d.z, 0, -d.x)), u = V(0, 1, 0); s = vmul(s, w); Mat m = mat(31, c, 45); m_quad(vadd(a, s), vadd(b, s), vsub(b, s), vsub(a, s), u, m); if (rail) { m_quad(vadd(a, s), vadd(b, s), vsub(b, s), vsub(a, s), V(0, -1, 0), m); u = V(0, w, 0); m_quad(vadd(a, u), vadd(b, u), vsub(b, u), vsub(a, u), s, m); m_quad(vadd(a, u), vadd(b, u), vsub(b, u), vsub(a, u), vmul(s, -1), m); } }
static void lines_make(void) {
    static int made = -1; int k = sk.loud > 0 ? 1 << 20 : 0; for (int i = 0; i < N_LINE; i++) k += (lines[i].n * 7 + lines[i].tricks * 131) * (i + 1) + lines[i].p[0][2]; if (k == made) return; made = k;
    for (int i = n_city; i < n_chunk; i++) { free(chunk[i].l[0]); free(chunk[i].l[1]); } n_chunk = n_city; n_pool = 0; m_sink(collect);
    static const uint16_t col[4] = {0x7FFF, 0x03FF, 0x451F, 0x7FE5};
    if (sk.loud > 0) for (int i = 0; i < sky_edges; i++) ribbon(edges[sky_edge0 + i].a, edges[sky_edge0 + i].b, .17f, true, col[i < 59 ? 0 : 1 + i / 40 % 3]);
    else for (int i = 0; i < N_LINE; i++) for (int k = 1; k < lines[i].n; k++) { const int16_t *a = lines[i].p[k - 1], *b = lines[i].p[k]; ribbon(V(a[0] / 32.f, a[1] / 32.f + .12f, a[2] / 32.f), V(b[0] / 32.f, b[1] / 32.f + .12f, b[2] / 32.f), .1f, false, col[1]); }
    chunks(); free(pool); pool = 0; cap_pool = n_pool = 0;
}
void model_begin(void) { n_pool = 0; m_sink(collect); }
Model model_end(void) { static const int o[3] = {0, 0, 0}; qsort(pool, n_pool, sizeof *pool, by_look); Model m = {compile(pool, n_pool, o, false), compile(pool, n_pool, o, true)}; n_pool = 0; return m; }

static uint32_t *sky_l[2]; static uint32_t *sky_make(bool loud);
// ---------------------------------------------------------------- set-up
static uint32_t inktab[2][8][32] __attribute__((section(".dtcm"))); static uint8_t *page; static int shown, bg;
void render_init(void) {
    videoSetMode(MODE_5_3D); vramSetBankB(VRAM_B_LCD); vramSetBankD(VRAM_D_MAIN_BG_0x06000000); textures();
    world_build(collect); chunks(); n_city = n_chunk; for (int i = 0; i < 2; i++) sky_l[i] = sky_make(i); skater_models(); free(pool); pool = 0; cap_pool = 0;
    glInit(); GFX_CONTROL = GL_TEXTURE_2D | GL_OUTLINE | GL_BLEND | GL_FOG | 8 << 8; glClearPolyID(63); glClearDepth(0x7FFF); glViewport(0, 0, 255, 191); GFX_ALPHA_TEST = 0;
    for (int i = 0; i < 32; i++) GFX_FOG_TABLE[i] = i * i * 118 / 961; GFX_FOG_OFFSET = 34;
    float n = .45f / 16, f = 700.f / 16; MATRIX_CONTROL = GL_PROJECTION; int32_t m[16] = {(int)(FOCAL / 128 * 4096), 0, 0, 0, 0, (int)(FOCAL / 96 * 4096), 0, 0, 0, 0, (int)(-(f + n) / (f - n) * 4096), -4096, 0, 0, (int)(-2 * f * n / (f - n) * 4096), 0}; for (int i = 0; i < 16; i++) MATRIX_LOAD4x4 = m[i]; MATRIX_CONTROL = GL_MODELVIEW;
    static const uint8_t B[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
    // tones fall on a few flat steps, which is what makes the dots line up into clean tints. [1]: dots twice the size, for a slam
    for (int big = 0; big < 2; big++) for (int y = 0; y < 8; y++) for (int v = 0; v < 32; v++) { int k = v < 2 ? 0 : v > 28 ? 16 : v < 6 ? 2 : v < 11 ? 4 : v < 14 ? 6 : v < 18 ? 8 : v < 21 ? 10 : v < 25 ? 12 : 14; uint32_t w = 0; for (int x = 0; x < 4; x++) { int X = big ? x >> 1 : x, Y = big ? y >> 1 & 3 : y & 3; w |= (uint32_t)(B[Y * 4 + X] < k ? 2 : 1) << (x * 8); } inktab[big][y][v] = w; }
    bg = bgInit(2, BgType_Bmp8, BgSize_B8_256x256, 0, 0); bgSetPriority(bg, 0); REG_BG0CNT = (REG_BG0CNT & ~3) | 3; dmaFillWords(0x01010101, BG_GFX, 0x20000); page = (uint8_t *)BG_GFX + 0x10000;
    BG_PALETTE[0] = BG_PALETTE[1] = RGB15(3, 3, 3); BG_PALETTE[2] = RGB15(28, 27, 25);
}
void capture_on(void) { REG_DISPCAPCNT = DCAP_BANK(DCAP_BANK_VRAM_B) | DCAP_SIZE(DCAP_SIZE_256x192) | DCAP_MODE(DCAP_MODE_A) | DCAP_SRC_A(DCAP_SRC_A_3DONLY) | DCAP_ENABLE; }
void top_flip(void) { bgSetMapBase(bg, shown ? 0 : 4); shown ^= 1; page = (uint8_t *)BG_GFX + (shown ? 0 : 0x10000); }
void render_mode(void) { bool part = sk.loud_in > 0; full_colour = sk.loud > 0 && sk.loud_in >= 1; if (part) REG_DISPCNT |= DISPLAY_BG0_ACTIVE; else REG_DISPCNT &= ~DISPLAY_BG0_ACTIVE; if (full_colour) REG_DISPCNT &= ~DISPLAY_BG2_ACTIVE; else REG_DISPCNT |= DISPLAY_BG2_ACTIVE; }
ITCM_CODE __attribute__((target("arm"), noinline, optimize("O3"))) static void ink_run(const uint32_t *s, uint32_t *d, const uint32_t *t, int n) {
    while (n--) { uint32_t a = *s++, b = *s++; *d++ = (t[a & 31] & 0xFF) | (t[a >> 16 & 31] & 0xFF00) | (t[b & 31] & 0xFF0000) | (t[b >> 16 & 31] & 0xFF000000); }
}
void ink_pass(bool title) {
    const uint32_t *s = (uint32_t *)VRAM_B; uint32_t *d = (uint32_t *)page; bool slam = sk.mode == M_SLAM && sk.slam_t < 1.6f; int ring = sk.loud_in > 0 ? (int)(sk.loud_in * 170) : 0;
    for (int y = 0; y < 192; y++, s += 128, d += 64) {
        const uint32_t *t = inktab[0][y & 7];
        if (slam) { bool him = y > 56 && y < 164; const uint32_t *c = inktab[1][y & 7]; if (!him) ink_run(s, d, c, 64); else { ink_run(s, d, c, 18); ink_run(s + 36, d + 18, t, 28); ink_run(s + 92, d + 46, c, 18); } }
        else ink_run(s, d, t, 64);
        if (ring) { int dy = abs(y - 104); if (dy < ring) { int w = (int)vsqrt(ring * ring - dy * dy), a = (128 - w) >> 2, b = (128 + w) >> 2; if (a < 0) a = 0; if (b > 64) b = 64; if (a > 0) d[a - 1] = 0x02020202; if (b < 64) d[b] = 0x02020202; for (int i = a; i < b; i++) d[i] = 0; } }
    }
    if (title) { static uint8_t strip_[256 * 48]; pad = (Pad){strip_, 256, 48}; d_clear(0); d_deco("Blackline", 128, 6, 36, 8, 1, 9); d_deco("Blackline", 128, 6, 36, 2, 2, 9); uint16_t *p = (uint16_t *)(page + 256 * 14); const uint8_t *q = strip_; for (int i = 0; i < 128 * 48; i++, q += 2) { if (!(q[0] | q[1])) continue; int o = p[i]; p[i] = (q[0] ? q[0] : o & 255) | (q[1] ? q[1] << 8 : o & 0xFF00); } }
}

// ---------------------------------------------------------------- where things are drawn
static int32_t view[9];
static void load(const int32_t r[9], float x, float y, float z);
static void load(const int32_t r[9], float x, float y, float z) {
    vec d = V(x - eye.x, y - eye.y, z - eye.z); for (int i = 0; i < 9; i++) MATRIX_LOAD4x3 = r[i];
    MATRIX_LOAD4x3 = (int32_t)(dot(d, eye_r) * 256); MATRIX_LOAD4x3 = (int32_t)(dot(d, eye_u) * 256); MATRIX_LOAD4x3 = (int32_t)(-dot(d, eye_f) * 256);
}
static vec org;
void at_world(vec o) { org = o; load(view, o.x, o.y, o.z); }
void at_basis(vec p, vec r, vec n, vec f, float s) { load(view, p.x, p.y, p.z); float k = 4096 * s; const vec *a[3] = {&r, &n, &f}; for (int i = 0; i < 3; i++) { MATRIX_MULT3x3 = (int32_t)(a[i]->x * k); MATRIX_MULT3x3 = (int32_t)(a[i]->y * k); MATRIX_MULT3x3 = (int32_t)(a[i]->z * k); } }
void draw_model(Model m) { uint32_t *l = colour ? m.loud : m.ink; if (l) glCallList(l); }
static bool textured; static uint32_t flagsof(int f, int id) { return POLY_ALPHA(f >> 8 ? f >> 8 : 31) | POLY_ID(id) | (f & 2 ? POLY_CULL_NONE : POLY_CULL_FRONT) | (f & 1 ? 0 : POLY_FOG); }
void pen(int ink, uint16_t loud, int id, int f) { GFX_TEX_FORMAT = 0; textured = false; GFX_POLY_FORMAT = flagsof(f, id); GFX_BEGIN = GL_QUADS; GFX_COLOR = colour ? loud : G(ink); }
void pen_tex(int t, int ink, uint16_t loud, int id) { GFX_TEX_FORMAT = tex_word[t]; GFX_PAL_FORMAT = pal_at[t][colour]; textured = true; GFX_POLY_FORMAT = flagsof(2, id); GFX_BEGIN = GL_QUADS; GFX_COLOR = colour ? loud : G(ink); }
static inline void vert(vec p) { int x = (int)((p.x - org.x) * 256), y = (int)((p.y - org.y) * 256), z = (int)((p.z - org.z) * 256); GFX_VERTEX16 = (uint16_t)x | (uint32_t)(uint16_t)y << 16; GFX_VERTEX16 = (uint16_t)z; }
void quad(vec a, vec b, vec c, vec d) { vert(a); vert(b); vert(c); vert(d); }
static inline void uv(int u, int v) { GFX_TEX_COORD = (uint16_t)(u * 16) | (uint32_t)(uint16_t)(v * 16) << 16; }
void quad_uv(vec a, vec b, vec c, vec d, int u0, int v0, int u1, int v1) { uv(u0, v1); vert(a); uv(u1, v1); vert(b); uv(u1, v0); vert(c); uv(u0, v0); vert(d); }
void strip(vec a, vec b, float w) { vec s = cross(vsub(b, a), vsub(a, eye)); float l = vlen(s); if (l < .001f) return; s = vmul(s, w / l); quad(vadd(a, s), vadd(b, s), vsub(b, s), vsub(a, s)); }
void bill(vec p, float w, float h, int u0, int u1, int v1) { vec s = vmul(vnorm(V(eye_r.x, 0, eye_r.z)), w), u = V(0, h, 0), a = vsub(p, s), b = vadd(p, s); quad_uv(a, b, vadd(b, u), vadd(a, u), u0, 0, u1, v1); }
bool seen(vec p, float r, float *dist) { vec d = vsub(p, eye); float f = dot(d, eye_f), s = absf(dot(d, eye_r)); *dist = f; return f > -r && f < far_view && s < f * .8f + r * 1.4f + 1; }

// ---------------------------------------------------------------- sky: two lists made once, and carried along with the eye

static void sv(float x, float y, float z) { op(OP_V16); word((uint16_t)(int)(x * 256) | (uint32_t)(uint16_t)(int)(y * 256) << 16); word((uint16_t)(int)(z * 256)); }
static void sc(int c) { op(OP_COLOR); word(c); }
static uint32_t *sky_make(bool loud) {
    static const float Y[5] = {-14, 4, 16, 40, 90}; static const uint8_t tone[5] = {13, 12, 5, 1, 0}; static const uint16_t band[4] = {0x2D5F, 0x355F, 0x4C38, 0x4809};
    dl_cap = 2600; dl = malloc(dl_cap * 4); if (!dl) return 0; dl_n = 1; cmd_n = 0; op(OP_TEX); word(0); op(OP_POLY); word(POLY_ALPHA(31) | POLY_ID(63) | POLY_CULL_NONE); op(OP_BEGIN); word(GL_QUADS);
    for (int i = 0; i < 12; i++) { float a = i * PI / 6, b = a + PI / 6, sa = sinf(a), ca = cosf(a), sb = sinf(b), cb = cosf(b); for (int k = 0; k < 4; k++) { float q = k == 3 ? 50 : 100; sc(loud ? band[k] : G(tone[k])); sv(sa * 100, Y[k], ca * 100); sv(sb * 100, Y[k], cb * 100); sc(loud ? band[k] : G(tone[k + 1])); sv(sb * q, Y[k + 1], cb * q); sv(sa * q, Y[k + 1], ca * q); } }
    static const float R_[3] = {34, 26, 20}; static const uint8_t t_[3] = {12, 16, 20}; static const uint16_t l_[3] = {0x451C, 0x31BF, 0x1E9F}; float X = 6, H = 27, Z = 96;       // the moon sits at the river end
    for (int k = 0; k < 3; k++) { sc(loud ? l_[k] : G(t_[k])); float z = Z - k * .8f, R = R_[k]; for (int i = 0; i < 12; i += 2) { sv(X, H, z); for (int j = 0; j < 3; j++) sv(X + sinf((i + j) * PI / 6) * R, H + cosf((i + j) * PI / 6) * R, z); } }
    sc(loud ? 0x5FFF : 0x7FFF); for (int i = 0; i < 22; i++) { float x = hashf(i, 1, 60) * 150 - 75, y = 34 + hashf(i, 2, 60) * 34, s = .28f; if (absf(x - 6) < 34 && y < 62) continue; sv(x, y, 78); sv(x + s, y, 78); sv(x + s, y + s, 78); sv(x, y + s, 78); }
    op(OP_TEX); word(tex_word[TX_MOON]); op(OP_PAL); word(pal_at[TX_MOON][loud]); op(OP_POLY); word(POLY_ALPHA(31) | POLY_ID(40) | POLY_CULL_NONE); op(OP_BEGIN); word(GL_QUADS); sc(0x7FFF); static const int8_t C[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}}; for (int i = 0; i < 4; i++) { op(OP_UV); word((C[i][0] > 0 ? 1024 : 0) | (C[i][1] > 0 ? 0 : 1024u << 16)); sv(X + C[i][0] * 15, H + C[i][1] * 15, Z - 3); }
    dl[0] = dl_n - 1; DC_FlushRange(dl, dl_n * 4); return dl;
}
static void sky(void) { int32_t m[9]; for (int i = 0; i < 9; i++) m[i] = view[i] * 3; load(m, eye.x, eye.y, eye.z); if (sky_l[colour]) glCallList(sky_l[colour]); }

#ifdef PROBE
extern volatile int32_t dbg[]; static uint32_t pt_;
#define PT_(i) { uint32_t q = cpuGetTiming(); dbg[i] = q - pt_; pt_ = q; }
#else
#define PT_(i)
#endif
void scene(float t) {
    colour = sk.loud_in > 0 && (sk.loud > 0 || sk.loud_in > .02f); float cy = cosf(cam.look), sy = sinf(cam.look), cp = cosf(cam.pitch), sp = sinf(cam.pitch), cr = cosf(cam.roll), sr = sinf(cam.roll);
    eye = cam.p; eye_f = V(sy * cp, sp, cy * cp); vec r = V(cy, 0, -sy), u = V(-sy * sp, cp, -cy * sp); eye_r = vadd(vmul(r, cr), vmul(u, sr)); eye_u = vsub(vmul(u, cr), vmul(r, sr));
    view[0] = eye_r.x * 4096; view[1] = eye_u.x * 4096; view[2] = -eye_f.x * 4096; view[3] = eye_r.y * 4096; view[4] = eye_u.y * 4096; view[5] = -eye_f.y * 4096; view[6] = eye_r.z * 4096; view[7] = eye_u.z * 4096; view[8] = -eye_f.z * 4096;
    // outlines: pale round dark things, ink round pale ones, and all dark when Loud. Ids come in eights
    for (int i = 0; i < 8; i++) GFX_EDGE_TABLE[i] = colour ? RGB15(3, 1, 5) : i < 4 || i == 6 ? 0x7FFF : 0;
    GFX_FOG_COLOR = (colour ? 0x2D5F : G(13)) | 31 << 16; { uint16_t c = colour ? 0x2D5F : G(13); GFX_CLEAR_COLOR = c | 31 << 16 | 63 << 24; }
    lines_make(); PT_(23) sky(); PT_(24)
    static uint8_t order[MAX_CHUNK]; static float near_[MAX_CHUNK]; int n = 0, ez = (int)(eye.z * 16), reach = (far_view + 40) * 16; float fl = vsqrt(eye_f.x * eye_f.x + eye_f.z * eye_f.z), fx = eye_f.x / fl, fz = eye_f.z / fl, wide = .86f + absf(eye_f.y) * .5f;
    for (int i = 0; i < n_chunk; i++) { const Chunk *c = &chunk[i]; int iz = c->o[2] - ez; if (iz > reach || iz < -reach) continue; float dx = c->x - eye.x, dz = c->z - eye.z, f = dx * fx + dz * fz, s = absf(dx * fz - dz * fx), ef = c->hx * absf(fx) + c->hz * absf(fz), es = c->hx * absf(fz) + c->hz * absf(fx); if (f + ef < -4 || f - ef > far_view || s - es > (f + ef) * wide + 6) continue; float k = f - ef; int j = n++; while (j && near_[j - 1] > k) { near_[j] = near_[j - 1]; order[j] = order[j - 1]; j--; } near_[j] = k; order[j] = i; }
    PT_(25) skater_draw(t); PT_(26) things_draw(t); PT_(27)                                      // first, so they are never what gets left out
    for (int i = 0; i < n; i++) { const Chunk *c = &chunk[order[i]]; load(view, c->o[0] / 16.f, c->o[1] / 16.f, c->o[2] / 16.f); if (c->l[colour]) glCallList(c->l[colour]); }
    PT_(28) GFX_FLUSH = GL_WBUFFERING;
}
