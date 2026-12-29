/* The sessions of the physio and of the trainer. */
#include "game.h"

#define TEXT_PHYSIO  0xD60B
#define TEXT_TRAINER 0xD6F8
#define TEXT_SKILLS  0xD73F
#define TEXT_WORDS   0xD174

static uint8_t trains;                  /* 1: the trainer */

static void sessions_draw(void)
{
    uint8_t i, y, v, x, n;

    for (i = 0, y = 15; i != SQUAD; ++i, y += 8) {
        v = trains ? training[i] : treatment[i];
        x = trains ? 120 : 72;
        band(x, y, 34, 8);
        if (!v)
            continue;
        if (trains) {
            ink = TINT_YELLOW;
            text_at(120, y, position_names + 2 * (v >> 3), 2);
        }
        ink = TINT_WHITE;
        text_at(x + 17, y, 0, 0);
        letter('0' + (v & 7));
        picture(trains ? PIC_MARK_BALL : PIC_MARK_CROSS, 0, 8, x + 25, y);
    }
    band(120, 184, 88, 8);
    n = sessions_left(trains);
    if (n > 10)
        n = 10;
    for (i = 0; i != n; ++i)
        picture(trains ? PIC_MARK_BALL : PIC_MARK_CROSS, 0, 8, 120 + 8 * i, 184);
}

static void skills_see(uint8_t i)
{
    man_t *m = man_of(club_of(ours), i);

    panel(0, 98, 118, 64, C_PAPER);
    ink = TINT_WHITE;
    px = 4;
    py = 101;
    name_print(m);
    ink = TINT_CYAN;
    text(TABLE(TEXT_SKILLS));
    skill_bars(m, 16, 128);
}

void *see_schedule(void)
{
    uint8_t i, y, x;
    club_t *c = club_of(ours);
    man_t *m;

    trains = sees;
    screen_new(LOOK_DESK, THEME_NAVY);
    panel(0, 0, 64, 32, C_PAPER);
    ink = TINT_CYAN;
    text(TABLE(trains ? TEXT_TRAINER : TEXT_PHYSIO));
    x = trains ? 0xA0 : 0x6A;
    for (i = 1, y = 15; (m = man_of(c, i)) != 0; ++i, y += 8) {
        ink = TINT_WHITE;
        px = x;
        py = y;
        name_print(m);
        if (!trains) {
            ink = m->fitness < FIT ? TINT_RED : TINT_GREEN;
            number_at(0x96, y, m->fitness);
            letter('%');
        }
        if (m->position) {
            ink = TINT_YELLOW;
            text_at(trains ? 0xF4 : 0xE0, y, position_names + 2 * m->position, 2);
        }
    }
    sessions_draw();
    exit_draw(216);
    screen_show();

    point_shape = trains ? POINT_INFO : POINT_CROSS;
    point_low = 0;
    for (;;) {
        if (!point_move())
            continue;
        if (point_y >= 0xAA && point_x >= 0xD2)
            return 0;
        i = (uint8_t)(point_y + 7 - 15) >> 3;
        ++i;
        if (point_y < 8 || point_x < x - 7 || point_x >= x + 50 || !man_of(c, i)) {
            if (trains) {
                ++point_shape;
                if (point_shape == 5)
                    point_shape = POINT_INFO;
                else if (point_shape == 8)
                    point_shape = 1;
            }
            continue;
        }
        if (trains && point_shape == POINT_INFO) {
            skills_see(i);
            continue;
        }
        session_change(trains, i, point_shape);
        sessions_draw();
    }
}
