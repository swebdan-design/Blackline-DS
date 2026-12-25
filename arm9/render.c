// The picture. The 3D chip draws the city in greys with its own outlines, the finished frame is captured to video memory,
// and the processor turns it into two inks. When Loud, the chip's colours go straight to the screen.
#include "gfx.h"
#include "draw.h"
#include "nj.h"
#include "nj_bin.h"
#include <stdlib.h>
#include <string.h>
#define FOCAL 165.f
int st_polys, st_verts, far_view = 230; bool full_colour, colour; vec eye_r, eye_u, eye_f; static vec eye;

// ---------------------------------------------------------------- textures: four colours each, painted here at start-up
typedef struct { uint8_t sw, sh; bool clear; uint16_t ink[4], loud[4]; int from; uint16_t rows; } Tex;     // size 8 << s. from: where it lies in Nightjar's art, 1 up. rows: if fewer than its size
#define G(v) ((v) * 0x421)
#define FIG {0, G(0), G(31), G(13)}
#define FOLK_(i, a, b, c) {2, 7, 1, FIG, {0, a, b, c}, NJ_FOLK + 1 + (i) * 7680, 960}
#define CAR_(i, a, b, c) {3, 2, 1, FIG, {0, a, b, c}, NJ_CAR + 1 + (i) * 1024, 0}, [TX_CAR + (i) * 2 + 1] = {2, 3, 1, FIG, {0, a, b, c}, NJ_CAR + 513 + (i) * 1024, 0}
static const Tex tex[TX_ALL] = {
    [TX_WALL0] = {2, 2, 0, {G(0), G(4), G(31), G(0)}, {G(20), G(24), 0x4BFF, 0x3C46}, NJ_WALL + 1, 0},
    [TX_WALL1] = {2, 2, 0, {G(5), G(8), G(31), G(1)}, {G(23), G(27), 0x4BFF, 0x3C46}, NJ_WALL + 1, 0},
    [TX_WALL2] = {2, 2, 0, {G(1), G(7), G(31), G(2)}, {0x3C46, G(29), 0x4BFF, 0x5CC8}, NJ_GLASS + 1, 0},
    [TX_SHOP] = {3, 3, 0, {G(11), G(31), G(31), G(0)}, {0x451F, 0x4BFF, 0x2A7F, 0x3C46}, NJ_SHOP + 1, 0},
    [TX_SIGN] = {4, 3, 0, {G(0), G(0), G(31), G(12)}, {0x3C46, 0x3C46, 0x4BFF, 0x7FFF}, NJ_SIGN + 1, 0},
    [TX_CAR] = CAR_(0, 0x2824, 0x03DF, 0x021F), [TX_CAR + 2] = CAR_(1, 0x2824, 0x7FFF, 0x7E8A), [TX_CAR + 4] = CAR_(2, 0x2824, 0x5FFF, 0x451F),
    [TX_FOLK] = FOLK_(0, 0x3C46, 0x37FF, 0x421F), [TX_FOLK + 1] = FOLK_(1, 0x2824, 0x7FF0, 0x7FFF), [TX_FOLK + 2] = FOLK_(2, 0x4C08, 0x4BFF, 0x1E9F), [TX_FOLK + 3] = FOLK_(3, 0x1C0F, 0x7FFF, 0x7E8A), [TX_FOLK + 4] = FOLK_(4, 0x3C46, 0x33FF, 0x451F),
    [TX_BROLLY] = {2, 1, 1, FIG, {0, 0x451F, 0x7FFF, G(13)}, NJ_BROLLY + 1, 0}, [TX_CART] = {2, 2, 1, FIG, {0, 0x1A5F, 0x7FFF, G(13)}, NJ_CART + 1, 0},
    [TX_MAN] = {3, 3, 1, FIG, {0, 0x451F, 0x37FF, 0x421F}, 1, 0},
    [TX_TAG] = {5, 2, 1, {0, G(31), G(0), G(31)}, {0, 0x7FFF, 0x421F, 0x03FF}}};
static uint32_t tex_word[TX_ALL]; static uint16_t pal_at[TX_ALL][2];
static uint8_t paint[256 * 64]; static int man_at, man_want = -1, man_now;
// his picture on foot changes with every step, so just the one is kept in video memory, and swapped in the blank between two pictures
void man_picture(int at) { man_want = at; }
static void man_send(void) { if (man_want < 0 || man_want == man_now) return; man_now = man_want; vramSetBankA(VRAM_A_LCD); dmaCopyWords(3, nj_bin + man_now, VRAM_A + man_at, 1024); vramSetBankA(VRAM_A_TEXTURE); }
static void textures(void) {
    uint32_t at = 0; uint16_t p = 0; DC_FlushRange(nj_bin, nj_bin_size); vramSetBankA(VRAM_A_LCD); vramSetBankF(VRAM_F_LCD); uint16_t *vp = VRAM_F;
    for (int t = 1; t < TX_ALL; t++) {
        const Tex *x = &tex[t]; int w = 8 << x->sw, h = 8 << x->sh; if (!x->from) { pad = (Pad){paint, w, h}; d_clear(0); }
        if (t == TX_TAG) { d_deco("Loud", 60, 5, 21, 8, 1, 14); d_deco("Loud", 60, 5, 21, 3, 2, 14); d_deco("Night", 190, 5, 21, 8, 1, 12); d_deco("Night", 190, 5, 21, 3, 2, 12); }
        uint16_t *d = VRAM_A + at / 2; int size = w * (x->rows ? x->rows : h) / 4; if (x->from) dmaCopyWords(3, nj_bin + x->from - 1, d, size); else for (int i = 0; i < w * h; i += 8) { int v = 0; for (int k = 0; k < 8; k++) v |= (paint[i + k] & 3) << (k * 2); d[i / 8] = v; }
        if (t == TX_MAN) man_at = at / 2;
        tex_word[t] = at >> 3 | 3 << 16 | x->sw << 20 | x->sh << 23 | 2 << 26 | (uint32_t)x->clear << 29; at += size;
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

// Feed the 3D chip a list. The library's own call waits for every copy channel to fall idle, and the ring of colour keeps one going
static void send_list(const uint32_t *l) { while (DMA_CR(0) & DMA_BUSY); DMA_SRC(0) = (uint32_t)(l + 1); DMA_DEST(0) = (uint32_t)&GFX_FIFO; DMA_CR(0) = DMA_FIFO | l[0]; while (DMA_CR(0) & DMA_BUSY); }
static uint32_t *sky_l[2]; static uint32_t *sky_make(bool loud); static int bg;
#define DISPLAY_VRAM_C_ (2 << 18)
#define WIN0_X (*(vu16 *)0x04000040)
// ---------------------------------------------------------------- set-up
void render_init(void) {
    sin_init(); videoSetMode(MODE_5_3D | DISPLAY_VRAM_C_); vramSetBankB(VRAM_B_LCD); vramSetBankC(VRAM_C_LCD); vramSetBankD(VRAM_D_MAIN_BG_0x06020000); vramSetBankE(VRAM_E_MAIN_BG); textures();
    world_build(collect); chunks(); n_city = n_chunk; for (int i = 0; i < 2; i++) sky_l[i] = sky_make(i); skater_models(); free(pool); pool = 0; cap_pool = 0;
    glInit(); GFX_CONTROL = GL_TEXTURE_2D | GL_OUTLINE | GL_BLEND | GL_FOG | 8 << 8; glClearPolyID(63); glClearDepth(0x7FFF); glViewport(0, 0, 255, 191); GFX_ALPHA_TEST = 0;
    for (int i = 0; i < 32; i++) GFX_FOG_TABLE[i] = i * 122 / 31; GFX_FOG_OFFSET = 34;
    float n = .45f / 16, f = 700.f / 16; MATRIX_CONTROL = GL_PROJECTION; int32_t m[16] = {(int)(FOCAL / 128 * 4096), 0, 0, 0, 0, (int)(FOCAL / 96 * 4096), 0, 0, 0, 0, (int)(-(f + n) / (f - n) * 4096), -4096, 0, 0, (int)(-2 * f * n / (f - n) * 4096), 0}; for (int i = 0; i < 16; i++) MATRIX_LOAD4x4 = m[i]; MATRIX_CONTROL = GL_MODELVIEW;
    // the dots. While the chip saves a picture to memory it can mix in a second one: here, half the picture and half this pattern. Each dot then
    // lands above or below the middle, and the palette makes the lower half ink and the upper half paper. It costs the processor nothing
    static const uint8_t B[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5}, FROM[16] = {4, 5, 8, 9, 12, 13, 14, 15, 18, 19, 20, 21, 24, 25, 28, 29};
    for (int y = 0; y < 192; y++) for (int x = 0; x < 256; x++) VRAM_C[y * 256 + x] = (32 - FROM[B[(y & 3) * 4 + (x & 3)]]) | 0x8000;
    // the saved picture has two bytes a dot. Read as a picture twice as wide with one byte a dot, and squeezed to half, only the red bytes are seen
    bg = bgInit(2, BgType_Bmp8, BgSize_B8_512x256, 8, 0); bgSetScale(bg, 512, 256); bgSetPriority(bg, 2); bgUpdate(); REG_BG0CNT = (REG_BG0CNT & ~3) | 1; dmaFillWords(0, (void *)0x06020000, 0x18000);
    for (int i = 0; i < 256; i++) BG_PALETTE[i] = i & 16 ? RGB15(28, 27, 25) : RGB15(3, 3, 3);
    // lettering over the picture
    dmaFillWords(0, (void *)0x06000000, 0x10000); REG_BG1CNT = BG_32x32 | BG_COLOR_256 | BG_MAP_BASE(0) | BG_TILE_BASE(1) | BG_PRIORITY(0); REG_BG1HOFS = REG_BG1VOFS = 0; REG_DISPCNT = (REG_DISPCNT & ~DISPLAY_BG0_ACTIVE) | DISPLAY_BG1_ACTIVE;
    WIN_IN = 0x3F & ~BIT(2); WIN_OUT = 0x3F & ~BIT(0); WIN0_Y0 = 0; WIN0_Y1 = 192;
}
// Every refresh: show the picture saved during the last one, and if a new one has been sent to the chip, save that as it is drawn
enum { INK, RING, LOUD }; static volatile int sent = -1; static int saving = -1, slam_; static uint16_t ring_[193];
bool picture_waiting(void) { return sent >= 0; }
void picture_tick(void) {
    static int seen_ = 1;                                               // 0: bank B is on show, 1: bank D
    if (saving >= 0) { if (saving) { vramSetBankB(VRAM_B_LCD); vramSetBankD(VRAM_D_MAIN_BG_0x06020000); } else { vramSetBankD(VRAM_D_LCD); vramSetBankB(VRAM_B_MAIN_BG_0x06020000); } seen_ = saving; saving = -1; }
    DMA_CR(2) = 0; if (sent < 0) { if (REG_DISPCNT & DISPLAY_WIN0_ON) goto ring; return; }
    int k = sent; sent = -1; man_send();
    if (k != LOUD) { saving = !seen_; REG_DISPCAPCNT = 8 | 8 << 8 | DCAP_BANK(saving ? DCAP_BANK_VRAM_D : DCAP_BANK_VRAM_B) | DCAP_SIZE(DCAP_SIZE_256x192) | DCAP_MODE(DCAP_MODE_BLEND) | DCAP_SRC_A(DCAP_SRC_A_3DONLY) | DCAP_ENABLE; }
    uint32_t c = REG_DISPCNT & ~(DISPLAY_BG0_ACTIVE | DISPLAY_BG2_ACTIVE | DISPLAY_WIN0_ON); REG_DISPCNT = c | (k == INK ? DISPLAY_BG2_ACTIVE : k == LOUD ? DISPLAY_BG0_ACTIVE : DISPLAY_BG0_ACTIVE | DISPLAY_BG2_ACTIVE | DISPLAY_WIN0_ON);
    if (slam_) { REG_BG2CNT |= BIT(6); REG_MOSAIC = 0x11 * slam_; } else REG_BG2CNT &= ~BIT(6);
    if (k == RING) ring: { DC_FlushRange(ring_, sizeof ring_); WIN0_X = ring_[0]; DMA_SRC(2) = (uint32_t)&ring_[1]; DMA_DEST(2) = (uint32_t)&WIN0_X; DMA_CR(2) = DMA_ENABLE | DMA_REPEAT | DMA_START_HBL | DMA_16_BIT | DMA_SRC_INC | DMA_DST_FIX | 1; }
}
static void picture_sent(void) {
    full_colour = sk.loud > 0 && sk.loud_in >= 1; bool part = sk.loud_in > 0 && !full_colour; slam_ = sk.mode == M_SLAM && sk.slam_t < .5f && !part ? 1 : 0;
    if (part) { int r = (int)(sk.loud_in * 170); for (int y = 0; y < 192; y++) { int d = abs(y - 104), w = d < r ? (int)vsqrt(r * r - d * d) : 0, a = 128 - w, b = 128 + w; if (a < 0) a = 0; if (b > 255) b = 255; ring_[y] = w ? a << 8 | b : 0; } ring_[192] = ring_[191]; }
    sent = full_colour ? LOUD : part ? RING : INK;
}
// big letters over the picture: 256 by 48 dots, drawn once and then only shown or hidden
void title_card(bool on) {
    static int was = -1; if (on == was) return; was = on; volatile uint16_t *map = (uint16_t *)0x06000000, *tile = (uint16_t *)0x06004000; if (!on) { for (int i = 0; i < 1024; i++) map[i] = 0; return; }
    static uint8_t strip_[256 * 48]; Pad keep = pad; pad = (Pad){strip_, 256, 48}; d_clear(0); d_deco("Blackline", 128, 6, 36, 8, 1, 9); d_deco("Blackline", 128, 6, 36, 2, 17, 9); pad = keep;
    for (int t = 0; t < 192; t++) { for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x += 2) { const uint8_t *q = strip_ + ((t >> 5) * 8 + y) * 256 + (t & 31) * 8 + x; tile[(t + 1) * 32 + y * 4 + x / 2] = q[0] | q[1] << 8; } map[(t >> 5) * 32 + 64 + (t & 31)] = t + 1; }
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
FAST void at_basis(vec p, vec r, vec n, vec f, float s) { load(view, p.x, p.y, p.z); float k = 4096 * s; const vec *a[3] = {&r, &n, &f}; for (int i = 0; i < 3; i++) { MATRIX_MULT3x3 = (int32_t)(a[i]->x * k); MATRIX_MULT3x3 = (int32_t)(a[i]->y * k); MATRIX_MULT3x3 = (int32_t)(a[i]->z * k); } }
void draw_model(Model m) { uint32_t *l = colour ? m.loud : m.ink; if (l) send_list(l); }
static bool textured; static uint32_t flagsof(int f, int id) { return POLY_ALPHA(f >> 8 ? f >> 8 : 31) | POLY_ID(id) | (f & 2 ? POLY_CULL_NONE : POLY_CULL_FRONT) | (f & 1 ? 0 : POLY_FOG); }
void pen(int ink, uint16_t loud, int id, int f) { GFX_TEX_FORMAT = 0; textured = false; GFX_POLY_FORMAT = flagsof(f, id); GFX_BEGIN = GL_QUADS; GFX_COLOR = colour ? loud : G(ink); }
void pen_tex(int t, int ink, uint16_t loud, int id) { GFX_TEX_FORMAT = tex_word[t]; GFX_PAL_FORMAT = pal_at[t][colour]; textured = true; GFX_POLY_FORMAT = flagsof(2, id); GFX_BEGIN = GL_QUADS; GFX_COLOR = colour ? loud : G(ink); }
static inline void vert(vec p) { int x = (int)((p.x - org.x) * 256), y = (int)((p.y - org.y) * 256), z = (int)((p.z - org.z) * 256); GFX_VERTEX16 = (uint16_t)x | (uint32_t)(uint16_t)y << 16; GFX_VERTEX16 = (uint16_t)z; }
void quad(vec a, vec b, vec c, vec d) { vert(a); vert(b); vert(c); vert(d); }
static inline void uv(int u, int v) { GFX_TEX_COORD = (uint16_t)(u * 16) | (uint32_t)(uint16_t)(v * 16) << 16; }
void quad_uv(vec a, vec b, vec c, vec d, int u0, int v0, int u1, int v1) { uv(u0, v1); vert(a); uv(u1, v1); vert(b); uv(u1, v0); vert(c); uv(u0, v0); vert(d); }
FAST void strip(vec a, vec b, float w) { vec s = cross(vsub(b, a), vsub(a, eye)); float l = vlen(s); if (l < .001f) return; s = vmul(s, w / l); quad(vadd(a, s), vadd(b, s), vsub(b, s), vsub(a, s)); }
void bill(vec p, float w, float h, int u0, int u1, int v1) { vec s = vmul(vnorm(V(eye_r.x, 0, eye_r.z)), w), u = V(0, h, 0), a = vsub(p, s), b = vadd(p, s); quad_uv(a, b, vadd(b, u), vadd(a, u), u0, 0, u1, v1); }
FAST bool seen(vec p, float r, float *dist) { vec d = vsub(p, eye); float f = dot(d, eye_f), s = absf(dot(d, eye_r)); *dist = f; return f > -r && f < far_view && s < f * .8f + r * 1.4f + 1; }

// ---------------------------------------------------------------- sky: two lists made once, and carried along with the eye

static void sv(float x, float y, float z) { op(OP_V16); word((uint16_t)(int)(x * 256) | (uint32_t)(uint16_t)(int)(y * 256) << 16); word((uint16_t)(int)(z * 256)); }
static void sc(int c) { op(OP_COLOR); word(c); }
static float sky_tone(float y) { static const uint8_t T[8] = {27, 22, 16, 11, 7, 4, 2, 2}; float k = clampf(y / 15.5f, 0, 6.99f); int i = (int)k; return T[i] + (T[i + 1] - T[i]) * (k - i); }
static void look_(int id) { op(OP_POLY); word(POLY_ALPHA(31) | POLY_ID(id) | POLY_CULL_NONE); op(OP_BEGIN); word(GL_QUADS); }
static uint32_t *sky_make(bool loud) {                                  // pale at the bottom, dark at the top, as over Nightjar's city
    static const uint16_t band[8] = {0x329F, 0x2D5F, 0x355F, 0x44FB, 0x4C98, 0x4C57, 0x4C36, 0x4809}; enum { N = 16 };
    dl_cap = 9000; dl = malloc(dl_cap * 4); if (!dl) return 0; dl_n = 1; cmd_n = 0; op(OP_TEX); word(0); look_(63);
    for (int i = 0; i < N; i++) { float a = i * 2 * PI / N, b = a + 2 * PI / N, sa = sinf(a) * 100, ca = cosf(a) * 100, sb = sinf(b) * 100, cb = cosf(b) * 100; sc(loud ? 0x3C46 : G(3)); sv(sa, -60, ca); sv(sb, -60, cb); sv(sb, -4, cb); sv(sa, -4, ca);      /* dark below the ground, in case a seam lets it show */ for (int k = -1; k < 6; k++) { float y = k < 0 ? -4 : k * 15.5f, y1 = k == 5 ? 125 : (k + 1) * 15.5f; int j = k < 0 ? 0 : k; sc(loud ? band[j] : G((int)sky_tone(y))); sv(sa, y, ca); sv(sb, y, cb); sc(loud ? band[k + 1] : G((int)sky_tone(y1))); sv(sb, y1, cb); sv(sa, y1, ca); } sc(loud ? band[6] : G(2)); sv(sa, 124, ca); sv(sb, 124, cb); sv(0, 124, 0); sv(0, 124, 0); }
    // the moon, over the river end, in three soft rings
    static const float R_[4] = {30, 23.5f, 18.5f, 14.5f}; static const uint8_t t_[4] = {0, 5, 10, 31}; static const uint16_t l_[4] = {0x451C, 0x31BF, 0x1E9F, 0x5FFF}; float X = 5, H = 33;
    for (int k = 0; k < 4; k++) { float z = 98 - k * .8f, R = R_[k]; for (int i = 0; i < 24; i++) { float a = i * PI / 12, b = a + PI / 12; int c0 = (int)(sky_tone(H) + (k == 3 ? 31 : t_[k])), c1 = (int)(sky_tone(H + cosf(a) * R) + t_[k]), c2 = (int)(sky_tone(H + cosf(b) * R) + t_[k]); if (k == 3) c1 = c2 = c0 = 31; if (c0 > 31) c0 = 31; if (c1 > 31) c1 = 31; if (c2 > 31) c2 = 31; sc(loud ? l_[k] : G(c0)); sv(X, H, z); sv(X, H, z); sc(loud ? l_[k] : G(c1)); sv(X + sinf(a) * R, H + cosf(a) * R, z); sc(loud ? l_[k] : G(c2)); sv(X + sinf(b) * R, H + cosf(b) * R, z); } }
    // thin cloud, and a few stars where it is dark enough for them
    for (int i = 0; i < 14; i++) { float a = i * .4488f + .25f, y = 20 + hashf(i, 3, 9) * 44, w = .16f + hashf(i, 1, 9) * .2f; int t = (int)sky_tone(y) - 6; if (t < 0) t = 0; sc(loud ? 0x3DBF : G(t)); for (int k = 0; k < 2; k++) { float p = a + k * .07f, q = a + w - k * .08f, Y = y - k * 1.8f; sv(sinf(p) * 92, Y, cosf(p) * 92); sv(sinf(q) * 92, Y, cosf(q) * 92); sv(sinf(q) * 92, Y + .75f, cosf(q) * 92); sv(sinf(p) * 92, Y + .75f, cosf(p) * 92); } }
    sc(loud ? 0x5FFF : 0x7FFF); for (int i = 0; i < 40; i++) { float a = hashf(i, 1, 60) * 2 * PI, y = 62 + hashf(i, 2, 60) * 50, x = sinf(a) * 88, z = cosf(a) * 88, s = .34f; sv(x, y, z); sv(x + s * cosf(a), y, z - s * sinf(a)); sv(x + s * cosf(a), y + s, z - s * sinf(a)); sv(x, y + s, z); }
    // the rest of the city, far off: two rows of towers that stand in the mist
    for (int row = 0; row < 2; row++) for (int i = 0; i < (row ? 34 : 46); i++) {
        int n = row ? 34 : 46; float a = (i + hashf(i, row, 71) * .5f) * 2 * PI / n, r = row ? 90 : 94, w = (1.6f + hashf(i, row, 72) * 2.6f) * (row ? 1.25f : 1), h = (row ? 5 : 9) + hashf(i, row, 73) * hashf(i, row, 74) * (row ? 20 : 30), d = absf(sinf(a) * r - X); if (cosf(a) > 0 && d < 20) h = minf(h, row ? 9 : 13); int hi = row ? 15 : 21, lo = 25; if (loud) hi = lo = 0;
        look_(row ? 40 + i % 4 : 44 + i % 3); float s = sinf(a), c = cosf(a), x = s * r, z = c * r; static const uint16_t lc[4] = {0x5CB4, 0x68D1, 0x4CF8, 0x58EE};
        for (int k = 0; k < 3; k++) { float W = w * (k == 0 ? 1 : k == 1 ? .62f : .1f), y0 = k == 0 ? -3 : k == 1 ? h : h * 1.22f, y1 = k == 0 ? h : k == 1 ? h * 1.22f : h * 1.5f; if (k == 1 && hashf(i, row, 75) < .35f) break; if (k == 2 && hashf(i, row, 76) < .6f) break; sc(loud ? lc[(i + row) & 3] : G(k ? hi : lo)); sv(x - c * W, y0, z + s * W); sv(x + c * W, y0, z - s * W); sc(loud ? lc[(i + row) & 3] : G(hi)); sv(x + c * W, y1, z - s * W); sv(x - c * W, y1, z + s * W); } }
    dl[0] = dl_n - 1; uint32_t *r = realloc(dl, dl_n * 4); if (r) dl = r; DC_FlushRange(dl, dl_n * 4); return dl;
}
static void sky(void) { int32_t m[9]; for (int i = 0; i < 9; i++) m[i] = view[i] * 3; load(m, eye.x, eye.y, eye.z); if (sky_l[colour]) send_list(sky_l[colour]); }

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
    GFX_FOG_COLOR = (colour ? 0x329F : G(26)) | 31 << 16; { uint16_t c = colour ? 0x329F : G(26); GFX_CLEAR_COLOR = c | 31 << 16 | 63 << 24; }
    lines_make(); PT_(23) sky(); PT_(24)
    static uint8_t order[MAX_CHUNK]; static float near_[MAX_CHUNK]; int n = 0, ez = (int)(eye.z * 16), reach = (far_view + 40) * 16; float fl = vsqrt(eye_f.x * eye_f.x + eye_f.z * eye_f.z), fx = eye_f.x / fl, fz = eye_f.z / fl, wide = .86f + absf(eye_f.y) * .5f;
    for (int i = 0; i < n_chunk; i++) { const Chunk *c = &chunk[i]; int iz = c->o[2] - ez; if (iz > reach || iz < -reach) continue; float dx = c->x - eye.x, dz = c->z - eye.z, f = dx * fx + dz * fz, s = absf(dx * fz - dz * fx), ef = c->hx * absf(fx) + c->hz * absf(fz), es = c->hx * absf(fz) + c->hz * absf(fx); if (f + ef < -4 || f - ef > far_view || s - es > (f + ef) * wide + 6) continue; float k = f - ef; int j = n++; while (j && near_[j - 1] > k) { near_[j] = near_[j - 1]; order[j] = order[j - 1]; j--; } near_[j] = k; order[j] = i; }
    PT_(25) skater_draw(t); PT_(26) things_draw(t); PT_(27)                                      // first, so they are never what gets left out
    for (int i = 0; i < n; i++) { const Chunk *c = &chunk[order[i]]; load(view, c->o[0] / 16.f, c->o[1] / 16.f, c->o[2] / 16.f); if (c->l[colour]) send_list(c->l[colour]); }
    PT_(28) GFX_FLUSH = GL_WBUFFERING; picture_sent();
}
