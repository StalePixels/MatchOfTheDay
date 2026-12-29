/* What more than one bank uses on the screen. */
#include "game.h"

uint8_t at_desk, waits_fire;            /* for the tests: what the program waits for */

/* The red strip at the bottom right, and the fire button. */
void fire_wait(void)
{
    ink = TINT_WHITE;
    button(190, 183, 66);
    text(TABLE(0xDC05));
    screen_show();
    waits_fire = 1;
    do {
        frame();
        keys_read();
    } while (!fire());
    waits_fire = 0;
}

void exit_draw(uint8_t x)
{
    ink = TINT_WHITE;
    button(x, 175, 32);
    text_at(x + 4, 177, TABLE(0xDBEB), 4);
}

/* --- a man -------------------------------------------------------------------------- */

#define TEXT_PANEL 0xD4DF
#define PANEL_X 136
#define PANEL_Y 8

const uint8_t *const position_names = TABLE(0xDBF7);

/* The four skills as bars. A skill at its best is green. */
void skill_bars(man_t *m, uint8_t x, uint8_t y)
{
    uint8_t i, w, c;

    for (i = 0; i != 4; ++i, y += 8) {
        w = m->now[i];
        c = w == m->best[i] ? TINT_GREEN : TINT_RED;
        if (m->best[i])
            box(x, y + 1, m->best[i], 6, C_ROW_2);
        if (w) {
            box(x, y + 1, w, 2, c + 1);
            box(x, y + 3, w, 2, c + 3);
            box(x, y + 5, w, 2, c + 5);
        }
    }
}

void man_panel(uint16_t n)
{
    static uint8_t f[5];
    man_t *m = man(n);

    panel(PANEL_X, PANEL_Y, 120, 160, C_PAPER);
    ink = TINT_CYAN;
    text(TABLE(TEXT_PANEL));
    ink = TINT_WHITE;
    px = 0x8A;
    py = 0x10;
    name_print(m);
    number_at(0x9A, 0x28, m->wage);
    number_at(0x9E, 0x38, m->morale);
    number_at(0xB6, 0x48, m->popularity);
    number_at(0xB6, 0x50, m->notoriety);
    number_at(0xA8, 0x98, m->fitness);
    skill_bars(m, 0x98, 0x70);
    man_face(f, n);
    box(208, 16, 40, 40, C_ROW_1);
    face(f, 208, 16);
}
