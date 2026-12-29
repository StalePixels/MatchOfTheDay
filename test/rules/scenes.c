/* The runners of src/screens/highlights.c, compiled for the computer. */
#define GAME_H
#define HOST
#include <stdint.h>
#include "../../src/rules/rules.h"

uint8_t part[16384];                    /* the original's second part */
static uint8_t *WINDOW;
#define PAGE_HIGH 0
#define window(p) (WINDOW = part + 8192 * (p))

/* what the rest of that file calls */
#define LOOK_STUDIO 0
#define LOOK_PITCH 0
#define PAGE_STUDIO 0
#define PAGE_PITCH 0
#define PAGE_PITCH_2 0
#define BLACK 0
#define TINT_YELLOW 0
#define TINT_MAGENTA 0
#define TINT_WHITE 0
#define TINT_DARK 0
#define SHADE 0
enum { PIC_TALK_HOST, PIC_TALK_GUEST, PIC_PLAYER_WAY0, PIC_PLAYER_BALL };
static uint8_t ink, shade, steps;
#define screen_new(a, b)
#define screen_show()
#define scene(a, b)
#define box(a, b, c, d, e)
#define text(a) (void)(a)
#define text_at(a, b, c, d)
#define letter(a)
#define picture(a, b, c, d, e)
#define pattern(a, b, c, d, e)
#define sprite(a, b, c, d, e) (void)(b), (void)(c), (void)(d), (void)(e)
#define wait50(a)
#define frame()

#include "../../src/screens/highlights.c"

uint8_t mem[65536];

void scene_start(uint8_t n, uint8_t back)
{
    turned = back;
    men_start(n);
}

uint8_t scene_pass(uint8_t *out)
{
    uint8_t i, over = men_pass();

    for (i = 0; i != MEN_ON; ++i) {
        *out++ = men[i].on;
        *out++ = men[i].x;
        *out++ = men[i].y;
        *out++ = men[i].way;
    }
    return over;
}
