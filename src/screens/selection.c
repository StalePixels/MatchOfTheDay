/* The choice of the team. The pointer is a position, or it shows a man. */
#include "game.h"

#define TEXT_SELECTION 0xD4B8
#define TEXT_TOO_MANY  0xD192
#define TEXT_NOT_FIT   0xD1A8

static uint16_t man_number(uint8_t place)
{
    return club_of(ours)->men[(uint8_t)(place - 1)];
}

static void position_draw(uint8_t i)
{
    uint8_t y = 8 + 8 * i;
    man_t *m = man_of(club_of(ours), i);

    band(0, y, 30, 8);
    if (!m)
        return;
    if (for_sale[(uint8_t)(i - 1)]) {
        ink = TINT_GREEN;
        text_at(0, y, position_names + 12, 2);
    }
    if (m->position) {
        ink = TINT_YELLOW;
        text_at(16, y, position_names + 2 * m->position, 2);
    }
}

static void positions_draw(void)
{
    uint8_t i;

    for (i = 1; i <= SQUAD; ++i)
        position_draw(i);
    team_count();
    band(106, 184, 14, 8);
    ink = TINT_YELLOW;
    number_at(0x46, 0xB8, count.all);
}

static void message(uint16_t t, uint8_t place)
{
    band(0, 176, 200, 8);
    if (!t)
        return;
    ink = TINT_RED;
    if (place) {
        px = 0;
        py = 176;
        name_print(man_of(club_of(ours), place));
    }
    text(TABLE(t));
}

/* 1 when the player may go. */
static uint8_t team_good(void)
{
    uint8_t bad = unfit_man();

    if (bad) {
        message(TEXT_NOT_FIT, bad);
        shown_man = man_number(bad);
        man_panel(shown_man);
        return 0;
    }
    team_count();
    if (count.all > count.in[SB] + 11) {
        message(TEXT_TOO_MANY, 0);
        return 0;
    }
    return 1;
}

void *see_selection(void)
{
    uint8_t i;
    club_t *c = club_of(ours);
    man_t *m;

    for (i = 0; i != SQUAD && c->men[i] != shown_man; ++i)
        ;
    if (i == SQUAD)
        shown_man = c->men[0];

    screen_new(LOOK_DESK, THEME_NAVY);
    ink = TINT_CYAN;
    text(TABLE(TEXT_SELECTION));
    ink = TINT_WHITE;
    px = 0x28;
    py = 0x10;
    for (i = 1; (m = man_of(c, i)) != 0; ++i)
        name_print(m);
    positions_draw();
    man_panel(shown_man);
    exit_draw(216);
    screen_show();

    point_shape = POINT_INFO;
    point_low = 0;
    for (;;) {
        if (!point_move())
            continue;
        if (!point_x && !point_y) {         /* the corner chooses the team */
            RULE(our_choice);
            positions_draw();
            continue;
        }
        if (point_y >= 0xAA && point_x >= 0xD2) {
            if (team_good())
                return 0;
            continue;
        }
        i = (point_y >> 3) - 1;
        if (point_y < 16 || point_x < 0x28 || point_x >= 0x60 || !man_of(c, i)) {
            if (++point_shape == 8)
                point_shape = 1;
            continue;
        }
        message(0, 0);
        if (shown_man != man_number(i)) {
            shown_man = man_number(i);
            man_panel(shown_man);
        }
        if (point_shape == POINT_INFO)
            continue;
        if (point_shape == POINT_FREE)
            for_sale[(uint8_t)(i - 1)] ^= 1;
        else
            position_change(i, point_shape);
        positions_draw();
    }
}
