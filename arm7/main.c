// The second processor: buttons, clock and the sound chip.
#include <nds.h>
#include "../shared.h"
static volatile SndShared *shared; static uint32_t gen[N_CH];
static void sound_tick(void) {
    if (!shared) return;
    for (int i = 0; i < N_CH; i++) {
        volatile SndCh *c = &shared->ch[i]; uint32_t cnt = c->cnt;
        if (!(cnt & BIT(31))) { SCHANNEL_CR(i) = 0; gen[i] = c->gen; continue; }
        if (c->gen != gen[i]) { gen[i] = c->gen; SCHANNEL_CR(i) = 0; SCHANNEL_SOURCE(i) = c->src; SCHANNEL_REPEAT_POINT(i) = 0; SCHANNEL_LENGTH(i) = c->len; SCHANNEL_TIMER(i) = c->timer; SCHANNEL_CR(i) = cnt; }
        else if (SCHANNEL_CR(i) & BIT(31)) { SCHANNEL_TIMER(i) = c->timer; SCHANNEL_CR(i) = cnt; }
    }
}
static void vblank(void) { inputGetAndSend(); }
static void address(u32 v, void *u) { (void)u; shared = (volatile SndShared *)v; }
int main(void) {
    enableSound(); readUserSettings(); ledBlink(0); touchInit(); irqInit(); fifoInit(); installSystemFIFO(); initClockIRQTimer(3);
    fifoSetValue32Handler(FIFO_USER_01, address, NULL); irqSet(IRQ_VBLANK, vblank); irqEnable(IRQ_VBLANK);
    timerStart(0, ClockDivider_1024, TIMER_FREQ_1024(128), sound_tick); REG_MASTER_VOLUME = 127;
    while (1) swiWaitForVBlank();
}
