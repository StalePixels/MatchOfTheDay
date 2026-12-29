/* The start, the clock, and one career after the other. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "irq/irq.h"
#include "game.h"

volatile uint8_t quiet;
uint8_t steps, restart, sees;

static volatile uint8_t pictures, fiftieths;
static uint8_t slow;                    /* 1: 60 pictures a second */
static uint8_t vectors[32 + 31];

static void frame_interrupt(void)
{
    static uint8_t part;

    ++pictures;
    if (slow && ++part == 6) {          /* 5 of 6 are a fiftieth */
        part = 0;
        return;
    }
    ++fiftieths;
}

void frame(void)
{
    static uint8_t last;
    uint8_t n = pictures;

    while (n == pictures)
        intrinsic_halt();
    n = fiftieths;
    steps = n - last;
    last = n;
    if (steps > 5)
        steps = 5;
}

void wait50(uint16_t n)
{
    while (n) {
        frame();
        n = n > steps ? n - steps : 0;
    }
}

int main(void)
{
    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);      /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    slow = sp_video_is_60hz();
    files_start();
    sp_irq_im2_on((void *)(((uint16_t)vectors + 31) & ~31), frame_interrupt);
    wait50(100);                            /* the loading screen */
    for (;;) {
        restart = 0;
        FAR(ui_start, BANK_UI);
        FAR(ui_desk, BANK_UI);
    }
}
