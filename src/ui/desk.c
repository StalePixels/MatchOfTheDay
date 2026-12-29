/* The desk: the diary of a day at the left, the icons at the right. */
#include <string.h>
#include "game.h"
#include "ui/office.h"

#define TEXT_DESK 0xDB6C
#define TEXT_ON   0xD1BF
#define TEXT_OFF  0xD1C5
#define TEXT_DAY  0xE0C4
#define ICON_PLACES 0xDC13              /* x, y of each of 12 */

/* The colours of the desk: 'paper' of the diary, its lines, the bar. */
#define PAPER_1  C_PAPER
#define LINE     C_ROW_2

#define ICON(n) (PIC_ICON_EMPTY + (n))

static uint8_t ink_paper(void)
{
    shade = 0;
    return TINT_DARK;
}

/* --- drawing ----------------------------------------------------------------------------- */

static void slots_draw(void)
{
    uint8_t i, y, *e = events + 5 * (uint8_t)(desk_day - 1);

    for (i = 0, y = 0; i != 5; ++i, y += 40)
        picture(ICON(*e++ & 0x7F), 0, 32, 32, y);
}

/* The ball at the slot now, and the name of the day. */
static void day_draw(void)
{
    uint8_t i, y;

    ink = ink_paper();
    box(72, 0, 54, 8, PAPER_1);
    box(6, 0, 24, 8, PAPER_1);
    memcpy(DAY_WEEK + 4, TABLE(TEXT_DAY) + 3 * (uint8_t)(desk_weekday - 1), 3);
    text(DAY_WEEK);
    number_at(70, 0, desk_week);
    for (i = 0, y = 16; i != 5; ++i, y += 40) {
        box(112, y, 8, 8, PAPER_1);
        if (desk_weekday == weekday && desk_week == week && slot == i + 1) {
            picture(PIC_MARK_BALL, 0, 8, 112, y);
        }
    }
}

static void switch_draw(void)
{
    box(188, 141, 24, 8, 0);
    ink = TINT_YELLOW;
    shade = SHADE;
    text(TABLE(highlights == 1 ? TEXT_ON : TEXT_OFF));
}

/* The hours in the diary, and the makers under the icons: one text. */
static void hours_draw(void)
{
    const uint8_t *t = TABLE(TEXT_DESK) + 1;

    while (*t != 255) {
        if (!*t) {
            px = t[1];
            py = t[2];
            t += 3;
            ink = ink_paper();
            if (px >= 128) {
                ink = TINT_GREY;
                shade = BLACK;
            }
            continue;
        }
        letter(*t++);
    }
}

static void desk_draw(void)
{
    uint8_t i, y;
    const uint8_t *p = TABLE(ICON_PLACES);

    screen_new(LOOK_DESK, THEME_PAPER);
    for (y = 0; y != 192; ++y)
        box(0, y, 128, 1, PAPER_1);
    for (y = 36; y < 192; y += 40)
        for (i = 0; i != 128; i += 8)
            box(i, y, 4, 1, LINE);
    /* the bar in the middle, and the three marks on it */
    for (i = 0; i != 8; ++i)
        box(128 + i, 0, 1, 192, 88 + i);
    box(136, 0, 120, 192, 6);
    panel(128, 24, 8, 24, TINT_YELLOW + 2);
    panel(128, 136, 8, 24, TINT_CYAN + 2);
    panel(128, 168, 8, 24, TINT_CYAN + 2);
    ink = ink_paper();
    text_at(129, 32, (const uint8_t *)"=", 1);
    text_at(129, 144, (const uint8_t *)">", 1);
    text_at(129, 176, (const uint8_t *)"<", 1);
    hours_draw();
    for (i = 1; i != 13; ++i, p += 2)
        picture(ICON(i), 0, 32, p[0], p[1]);
    switch_draw();
    slots_draw();
    day_draw();
}

/* --- an icon in the hand --------------------------------------------------------------------- */

static uint8_t hand;                    /* the icon, or 0 */

static void hand_take(uint8_t n)
{
    uint8_t i;
    const uint8_t *p = TABLE(ICON_PLACES) + 2 * (uint8_t)(n - 1);

    hand = n;
    for (i = 0; i != 4; ++i)
        pattern(8 + i, ICON(n), i & 2 ? 16 : 0, i & 1 ? 16 : 0, 16);
    point_x = p[0];
    point_y = p[1];
}

static void hand_draw(uint8_t off)
{
    uint8_t i;

    for (i = 0; i != 4; ++i)
        sprite(1 + i, point_x + (i & 1 ? 16 : 0), point_y + (i & 2 ? 16 : 0), off, 8 + i);
}

/* 8 pixels in 2 fiftieths. Returns 1 when it is put down. */
static uint8_t hand_move(void)
{
    uint8_t i;

    hand_draw(0);
    frame();
    keys_read();
    for (i = steps; i; --i) {
        if (keys & KEY_LEFT)
            point_x = point_x > 4 ? point_x - 4 : 0;
        if (keys & KEY_RIGHT)
            point_x = point_x < 220 ? point_x + 4 : 224;
        if (keys & KEY_UP)
            point_y = point_y > 4 ? point_y - 4 : 0;
        if (keys & KEY_DOWN)
            point_y = point_y < 156 ? point_y + 4 : 160;
    }
    return fire();
}

/* 1: a slot that has gone, or a fixed event. */
static uint8_t slot_closed(uint8_t i)
{
    return (events[(uint8_t)(5 * (desk_day - 1) + i)] & FIXED)
        || (desk_weekday == weekday && desk_week == week && i + 1 < slot);
}

static void hand_put(void)
{
    uint8_t i, y;

    if (point_x >= 8 && point_x < 64) {
        for (i = 0, y = 16; y < point_y; y += 40)
            ++i;
        if (i < 5) {
            if (slot_closed(i))
                return;
            events[(uint8_t)(5 * (desk_day - 1) + i)] = hand;
            slots_draw();
        }
    }
    hand_draw(1);
    hand = 0;
    point_x += 8;
    point_y += 8;
    if (point_y > 176)
        point_y = 176;
}

/* --- events ------------------------------------------------------------------------------------ */

static void match_day(void)
{
    if (weekday == 3) {
        RULE(cup_play);
        if (cup_ours && highlights)
            SCREEN(see_highlights);
        SCREEN(see_results);
        return;
    }
    screen_new(LOOK_DESK, THEME_BLACK);
    text(TABLE(0xD1CC));
    screen_show();
    RULE(league_day);
    if (highlights == 1)
        SCREEN(see_highlights);
    SCREEN(see_results);
}

void *ui_deals(void);                   /* deals.c: men who come and go */
void *ui_job(void);

static void event_run(uint8_t n)
{
    switch (n) {
    case 1:
        SCREEN(see_selection);
        break;
    case 2:
        office_physio();
        break;
    case 3:
        ui_deals();
        break;
    case 4:
        office_trainer();
        break;
    case 5:
        office_scout();
        break;
    case 6:
        SCREEN(see_matches);
        break;
    case EVENT_MATCH:
        match_day();
        break;
    case EVENT_NEWS:
        office_news();
    }
}

/* The original takes 1 from the high part of the random number on every frame. Here the
 * frames at the desk count, so a game that is loaded does not repeat itself. */
static uint16_t desk_time;

/* The slot now. Returns 1 when the desk has to be drawn again. */
static uint8_t slot_run(void)
{
    uint8_t n = events[(uint8_t)(slot - 1)] & 0x7F, r;

    if (desk_weekday != weekday || desk_week != week)
        return 0;
    at_desk = 0;
    M16(0x88EF) -= desk_time;
    RULE(scout_reports);
    if (n)
        event_run(n);
    if (restart)
        return 1;
    r = (uint8_t)(uint16_t)RULE(slot_done);
    if (r)
        desk_day = 1;
    if (r == 2) {
        SCREEN(see_season);
        screen_new(LOOK_DESK, THEME_BLACK);
        text(TABLE(0xD1CC));
        screen_show();
        RULE(season_end);
        return 1;
    }
    if (n)
        return 1;
    slots_draw();
    day_draw();
    at_desk = 1;
    return 0;
}

static void day_turn(uint8_t forward)
{
    if (forward) {
        if (desk_day == 6)
            return;
        ++desk_day;
        if (++desk_weekday == 7) {
            desk_weekday = 1;
            ++desk_week;
        }
    } else {
        if (desk_day == 1)
            return;
        --desk_day;
        if (!--desk_weekday) {
            desk_weekday = 6;
            --desk_week;
        }
    }
    slots_draw();
    day_draw();
}

/* --- the tape, now on the card -------------------------------------------------------------------- */

#define TEXT_SAVE  0xE235
#define TEXT_ERROR 0xE258

static void save_error(void)
{
    screen_new(LOOK_DESK, THEME_NAVY);
    panel(32, 80, 192, 24, C_PAPER);
    text(TABLE(TEXT_ERROR));
    fire_wait();
}

static void save_menu(void)
{
    uint8_t x;

    screen_new(LOOK_DESK, THEME_NAVY);
    boxes(6, 4);
    text(TABLE(TEXT_SAVE));
    exit_draw(216);
    screen_show();
    point_shape = POINT_CROSS;
    for (;;) {
        if (!point_move())
            continue;
        if (point_y >= 170 && point_x >= 202)
            return;
        x = point_x >> 3;
        if (point_y >> 3 != 11)
            continue;
        if (x >= 6 && x < 12) {
            if (game_load())
                save_error();
            return;
        }
        if (x >= 18 && x < 24) {
            if (game_save())
                save_error();
            return;
        }
    }
}

static void credits(void)
{
    screen_new(LOOK_DESK, THEME_NAVY);
    text(TABLE(0xD1DF));
    text(TABLE(0xD216));
    screen_show();
    do {
        frame();
        keys_read();
    } while (!fire());
}

/* --- the pointer on the desk ------------------------------------------------------------------------ */

/* The icon under the pointer, or 0. The four rows and three columns have 8 pixels
 * between them. */
static uint8_t icon_at(void)
{
    uint8_t row, column, y = point_y + 7, x = point_x + 8;
    const uint8_t *p = TABLE(ICON_PLACES);

    for (row = 0; row != 4; ++row)
        for (column = 0; column != 3; ++column, p += 2)
            if (x >= p[0] && x < p[0] + 32 && y >= p[1] && y < p[1] + 32)
                return row * 3 + column + 1;
    return 0;
}

/* An event that is not fixed goes away when the player presses on it. */
static void slot_clear(void)
{
    uint8_t i = (uint8_t)(point_y + 7) / 40;

    if ((uint8_t)(point_y + 7) % 40 >= 32 || slot_closed(i))
        return;
    events[(uint8_t)(5 * (desk_day - 1) + i)] = 0;
    slots_draw();
}

/* Returns 1 when the desk has to be drawn again. */
static uint8_t desk_press(void)
{
    uint8_t n;

    if (point_x >= 0x7A && point_x < 0x82) {
        if (point_y >= 0x12 && point_y < 0x2A)
            return slot_run();
        if (point_y >= 0x81 && point_y < 0x99)
            day_turn(1);
        else if (point_y >= 0xA1)
            day_turn(0);
        return 0;
    }
    if (point_x >= 0x1A && point_x < 0x3A) {
        slot_clear();
        return 0;
    }
    n = icon_at();
    if (!n)
        return 0;
    if (n < 7) {
        point_hide();
        hand_take(n);
        return 0;
    }
    switch (n) {
    case 7:
        SCREEN(see_cash);
        break;
    case 8:
        SCREEN(see_table);
        break;
    case 9:
        SCREEN(see_fixtures);
        break;
    case 10:
        save_menu();
        break;
    case 11:
        highlights ^= 1;
        switch_draw();
        return 0;
    default:
        credits();
    }
    return 1;
}

void *ui_desk(void)
{
    while (!restart) {
        desk_draw();
        screen_show();
        point_low = 0;
        point_shape = POINT_CROSS;
        hand = 0;
        at_desk = 1;
        for (;;) {
            uint8_t f = hand ? hand_move() : point_move();

            desk_time += steps;
            if (!f)
                continue;
            if (hand)
                hand_put();
            else if (desk_press())
                break;
        }
    }
    return 0;
}
