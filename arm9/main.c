// The loop: 60 pictures a second. The lower screen is drawn in the time left over.
#include <nds.h>
#include <string.h>
#include "audio.h"
#include "render.h"
#include "ui.h"
volatile int32_t dbg[64] __attribute__((aligned(32)));                  // read by the emulator tests
static volatile uint32_t frames; static void vbl(void) { frames++; picture_tick(); audio_tick(); }
static uint32_t keys(uint32_t k) { static const uint16_t m[12][2] = {{KEY_A, B_A}, {KEY_B, B_B}, {KEY_X, B_X}, {KEY_Y, B_Y}, {KEY_L, B_L}, {KEY_R, B_R}, {KEY_UP, B_UP}, {KEY_DOWN, B_DOWN}, {KEY_LEFT, B_LEFT}, {KEY_RIGHT, B_RIGHT}, {KEY_SELECT, B_SELECT}, {KEY_START, B_START}}; uint32_t r = 0; for (int i = 0; i < 12; i++) if (k & m[i][0]) r |= m[i][1]; return r; }
#ifdef PROBE                                                            // tests only: be put somewhere
#define dbg ((volatile int32_t *)memUncached((void *)dbg))
static void probe(void) { if (!dbg[32]) return; if (dbg[32] == 1) { sk.p = V(dbg[33] / 16.f, dbg[34] / 16.f, dbg[35] / 16.f); float a = dbg[36] / 1000.f; sk.f = V(sinf(a), 0, cosf(a)); sk.face = a; sk.n = V(0, 1, 0); sk.spd = dbg[37] / 16.f; sk.v = vmul(sk.f, sk.spd); sk.mode = dbg[38]; sk.vert = sk.fakie = false; sk.ground = sk.mode == M_WALK; cam.yaw = a; cam.p = vadd(vmad(sk.p, sk.f, -6.3f), V(0, 2.9f, 0)); world_dirty(); } if (dbg[32] == 2) cheat[dbg[33]] = dbg[34]; if (dbg[32] == 3) ride = dbg[33]; dbg[32] = 0; }
#undef dbg
#endif
#define REFRESH 560190                                                  // timer ticks from one refresh to the next
static int hungry;
int main(void) {
    soundEnable(); render_init(); ui_init(); sim_init(); save_init(); audio_init(); irqSet(IRQ_VBLANK, vbl); irqEnable(IRQ_VBLANK); cpuStartTiming(0);
    uint32_t last = frames; float t = 0;
    while (1) {
        while (frames == last || picture_waiting()) swiWaitForVBlank();
        uint32_t d = frames - last, d0 = d; last = frames;
        uint32_t a = cpuGetTiming(); scanKeys(); uint32_t held = keys(keysHeld()), dn = keys(keysDown());
#ifdef PROBE
        probe();
#endif
        int page = ui_page; ui_step(dn); static uint32_t spent; if (ui_page != UI_PLAY || page != UI_PLAY) spent = held; spent &= held; held &= ~spent; dn &= ~spent;       /* a button that worked a menu does nothing more until it is let go */ audio_quiet = ui_page != UI_PLAY; if (d > 4) d = 4;
        if (ui_page == UI_PLAY && page == UI_PLAY) { for (uint32_t i = 0; i < d; i++) { sim_step(held, i ? 0 : dn); cam_step(); audio_event(sk.ev); if (sk.ev & EV_PILL) ui_say("LOUD! RIDE THE WALLS AND THE SKY"); if (sk.ev & EV_LINE) ui_say("LINE LANDED"); if (sk.ev & EV_NOD) ui_say("THE GUARD LIKED THAT ONE"); if (sk.ev & EV_OUT) ui_say("WALKED OUT OF THE SQUARE"); if (sk.ev & EV_VALVE) ui_say("THE WATER IS GOING DOWN"); if (sk.ev & (EV_LINE | EV_VALVE | EV_TAG)) dbg[31]++; sk.ev = 0; } t += d / 60.f; }
        else if (ui_page == UI_TITLE) { t += d / 60.f; float q = t * .07f; vec c = V(sinf(q) * 6, 9 + sinf(t * .11f) * 3, 90 + 60 * (1 - cosf(q * .5f))); cam.p = c; cam.look = sinf(t * .05f) * .5f; cam.pitch = -.08f; cam.roll = 0; if (page != UI_TITLE) sim_init(); }
        if (page == UI_TITLE && ui_page != UI_TITLE) { cam.yaw = 0; cam.p = vadd(sk.p, V(0, 2.9f, -6.3f)); }
        title_card(ui_page == UI_TITLE); uint32_t b = cpuGetTiming(); scene(t); uint32_t e = cpuGetTiming();
#ifdef PROBE
        if (frames == last) { while (GFX_STATUS & BIT(27)) if (GFX_VERTEX_RAM_USAGE) break; dbg[19] = GFX_VERTEX_RAM_USAGE; dbg[20] = GFX_POLYGON_RAM_USAGE; if (dbg[19] > dbg[21]) dbg[21] = dbg[19]; if (dbg[20] > dbg[22]) dbg[22] = dbg[20]; }
#endif
        uint32_t h = cpuGetTiming(); if (h - a < REFRESH - 60000) ui_draw(t, a + REFRESH - 26000); else if (++hungry > 3) ui_draw(t, h + 60000); if (h - a < REFRESH - 60000) hungry = 0; uint32_t i = cpuGetTiming();       // a long picture still leaves a little for the lower screen
        dbg[0] = d; dbg[1] = b - a; dbg[2] = e - b; dbg[3] = ui_done; dbg[4] = i - h; dbg[5]++; if (i - h > (uint32_t)dbg[29]) dbg[29] = i - h; if (e - b > (uint32_t)dbg[30]) dbg[30] = e - b; if (d0 > 4) dbg[18]++; if (d > 1) dbg[6]++; dbg[7] = sk.mode; dbg[8] = (int)(sk.p.x * 16); dbg[9] = (int)(sk.p.y * 16); dbg[10] = (int)(sk.p.z * 16); dbg[11] = (int)(sk.spd * 16); dbg[12] = ui_page; dbg[13] = ride; dbg[14] = sk.tricks; dbg[15] = (int)(sk.loud * 16); dbg[16] = sk.vert; dbg[17] = full_colour;
        DC_FlushRange((void *)dbg, 128);
    }
}
