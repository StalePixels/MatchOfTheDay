/* The four controls of the original, and the pointer. */
#include <stdint.h>
#include <z80.h>
#include "game.h"

uint8_t controls = 1, keys;
uint8_t point_x = 0x78, point_y = 0x58, point_low, point_shape;

/* Port and bit of left, right, up, down and fire, of each of the four. */
#define CONTROLS 0xE0D6

void keys_read(void)
{
    const uint8_t *p = TABLE(CONTROLS) + (uint8_t)((controls - 1) * 10);
    uint8_t bit, k = 0, v;

    for (bit = 1; bit != 32; bit <<= 1, p += 2) {
        if (p[0])
            v = ~z80_inp((uint16_t)p[0] << 8 | 0xFE);
        else
            v = z80_inp(0x001F);
        if (v & p[1])
            k |= bit;
    }
    keys = k;
}

static uint8_t held = 1;

uint8_t fire(void)
{
    if (!(keys & KEY_FIRE)) {
        held = 0;
        return 0;
    }
    if (held)
        return 0;
    held = 1;
    return 1;
}

uint8_t number_key(void)
{
    uint8_t n, v = ~z80_inp(0xF7FE) & 31;

    for (n = 1; v; ++n, v >>= 1)
        if (v & 1)
            return n;
    return 0;
}

/* --- the pointer ------------------------------------------------------------------ */

void point_draw(void)
{
    if (point_shape == POINT_NONE)
        point_hide();
    else
        sprite(0, point_x, point_y, 0, point_shape);
}

void point_hide(void)
{
    sprite(0, 0, 0, 1, 0);
}

#define MOST_X 240
#define MOST_Y 176

/* 2 pixels in a fiftieth, and 4 after 15 of them. */
uint8_t point_move(void)
{
    static uint8_t held_for;
    uint8_t n, i;

    point_draw();
    frame();
    keys_read();
    if (!(keys & 15))
        held_for = 0;
    for (i = steps; i; --i) {
        if (!(keys & 15))
            break;
        n = 2;
        if (held_for == 15)
            n = 4;
        else
            ++held_for;
        if (keys & KEY_LEFT)
            point_x = point_x > n ? point_x - n : 0;
        if (keys & KEY_RIGHT)
            point_x = point_x < MOST_X - n ? point_x + n : MOST_X;
        if (keys & KEY_UP)
            point_y = point_y > n ? point_y - n : 0;
        if (keys & KEY_DOWN)
            point_y = point_y < MOST_Y - n ? point_y + n : MOST_Y;
    }
    if (point_y < point_low)
        point_y = point_low;
    return fire();
}
