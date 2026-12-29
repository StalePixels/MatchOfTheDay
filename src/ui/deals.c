/* Men who come and go: the offers, the lists of the scout, and the staff. */
#include <string.h>
#include "game.h"

#define TEXT_MENU     0xD7F4
#define TEXT_SALE     0xD859
#define TEXT_SELL     0xD954
#define TEXT_LIST_BUY 0xD873
#define TEXT_LIST_FREE 0xD8E2
#define TEXT_BUY      0xD89F
#define TEXT_FREE     0xD913
#define TEXT_NO_MONEY 0xCF4F
#define TEXT_FULL     0xCF6C
#define TEXT_JOB      0xD107

/* The box under the pointer in a column of boxes from y, or 255. */
static uint8_t box_ask(uint8_t n)
{
    uint8_t y, i;

    point_shape = POINT_CROSS;
    point_low = 0;
    for (;;) {
        if (!point_move())
            continue;
        if (point_x < 0x32 || point_x >= 0xB8)
            continue;
        y = point_y + 7;
        for (i = 0; i != n; ++i)
            if ((uint8_t)(y - 31 - 16 * i) < 10)
                return i;
    }
}

#define ASK_BACK   1
#define ASK_NEXT   2
#define ASK_ACCEPT 3
#define ASK_LEAVE  4

/* The boxes at the left of a man. */
static uint8_t side_ask(void)
{
    uint8_t row;

    for (;;) {
        if (!point_move() || point_x >= 64)
            continue;
        row = (uint8_t)(point_y + 4) >> 3;
        if (row >= 21)
            return ASK_LEAVE;
        if (row == 11)
            return ASK_BACK;
        if (row == 14)
            return ASK_NEXT;
        if (row == 17)
            return ASK_ACCEPT;
    }
}

static void notice(uint16_t t)
{
    screen_new(LOOK_DESK, THEME_NAVY);
    panel(16, 36, 224, 36, C_PAPER);
    text(TABLE(t));
    fire_wait();
}

/* --- the lists of the scout ------------------------------------------------------------- */

static uint8_t *list;                   /* 20 of team and place */

static uint8_t list_count(void)
{
    uint8_t n = 0;

    while (n != SQUAD && list[(uint8_t)(2 * n)])
        ++n;
    return n;
}

static uint16_t list_man(uint8_t i)
{
    const uint8_t *p = list + (uint8_t)(2 * i);

    return club_of(p[0])->men[(uint8_t)(p[1] - 1)];
}

static void deal_draw(uint8_t i)
{
    uint16_t n = list_man(i);

    if (market_paid) {
        band(50, 56, 40, 9);
        ink = TINT_YELLOW;
        number_at(0x20, 0x38, MUL(man(n)->wage, 10));
    }
    man_panel(n);
}

/* One man after the other, from the list. Returns when the player leaves, or after a
 * deal. */
static void deal_see(uint8_t i)
{
    uint8_t r;

    screen_new(LOOK_DESK, THEME_NAVY);
    boxes(11, 5);
    text(TABLE(market_paid ? TEXT_BUY : TEXT_FREE));
    deal_draw(i);
    screen_show();
    for (;;) {
        switch (side_ask()) {
        case ASK_LEAVE:
            return;
        case ASK_BACK:
            if (!i)
                continue;
            --i;
            break;
        case ASK_NEXT:
            if (i + 1 >= list_count())
                continue;
            ++i;
            break;
        default:
            market_place = i;
            r = (uint8_t)(uint16_t)RULE(market_buy);
            if (r)
                notice(r == 1 ? TEXT_FULL : TEXT_NO_MONEY);
            return;
        }
        deal_draw(i);
    }
}

static void list_see(uint8_t paid)
{
    uint8_t i, n;

    market_paid = paid;
    list = paid ? signings : free_men;
    for (;;) {
        screen_new(LOOK_DESK, THEME_NAVY);
        panel(88, 10, 80, 164, C_PAPER);
        text(TABLE(paid ? TEXT_LIST_BUY : TEXT_LIST_FREE));
        px = 0x63;
        py = 0x0E;
        n = list_count();
        for (i = 0; i != n; ++i)
            name_print(man(list_man(i)));
        exit_draw(216);
        screen_show();
        point_shape = POINT_INFO;
        point_low = 0;
        for (;;) {
            if (!point_move())
                continue;
            if (point_y >= 0xAA && point_x >= 0xD2)
                return;
            if (point_y < 8 || point_x < 0x5B || point_x >= 0x95)
                continue;
            i = (point_y >> 3) - 1;
            if (i < n)
                break;
        }
        point_shape = POINT_CROSS;
        deal_see(i);
    }
}

/* --- a club asks for a man --------------------------------------------------------------------- */

static void sale(void)
{
    uint16_t n;

    screen_new(LOOK_DESK, THEME_NAVY);
    boxes(19, 2);
    text(TABLE(TEXT_SALE));
    screen_show();
    if (box_ask(2))
        return;
    n = club_of(ours)->men[(uint8_t)(M(0x89CD) - 1)];
    market_price = MUL(man(n)->wage, 10);
    screen_new(LOOK_DESK, THEME_NAVY);
    boxes(16, 3);
    text(TABLE(TEXT_SELL));
    ink = TINT_YELLOW;
    text_at(0x10, 0x58, (const uint8_t *)team_name(asked_by), 16);
    number_at(0x10, 0x40, market_price);
    man_panel(n);
    screen_show();
    for (;;)
        switch (side_ask()) {
        case ASK_ACCEPT:
            RULE(market_sell);
            return;
        case ASK_LEAVE:
            return;
        }
}

static void job(void)
{
    screen_new(LOOK_DESK, THEME_NAVY);
    boxes(29, 3);
    text(TABLE(TEXT_JOB));
    ink = TINT_YELLOW;
    text_at(0xA0, 0x38, (const uint8_t *)team_name(offer_team), 16);
    screen_show();
    point_shape = POINT_CROSS;
    point_low = 0;
    for (;;) {
        if (!point_move() || point_x < 0x62 || point_x >= 0x90)
            continue;
        if (point_y >= 0x5A && point_y < 0x62) {
            RULE(job_take);
            return;
        }
        if (point_y >= 0x6A && point_y < 0x72)
            return;
    }
}

/* --- the staff ------------------------------------------------------------------------------------- */

#define TEXT_LABELS 0xD7A8
#define TEXT_ACCEPT 0xDBF0
#define SKILLS      0xD174              /* 6 words of 5 */

static void staff_mark(uint8_t n, uint8_t c)
{
    uint8_t x = 40 * (uint8_t)(n - 1) + 8;

    box(x - 2, 6, 40, 2, c);
    box(x - 2, 48, 40, 2, c);
    box(x - 2, 6, 2, 44, c);
    box(x + 37, 6, 2, 44, c);
}

static void staff_draw(uint16_t kind, uint8_t n)
{
    staff_t *p = staff(kind, n);

    box(128, 92, 80, 48, C_PAPER);
    ink = TINT_WHITE;
    text_at(0x80, 0x60, (const uint8_t *)p->name, 11);
    number_at(0x68, 0x70, p->wage);
    ink = TINT_YELLOW;
    text_at(0x80, 0x80, TABLE(SKILLS) + 5 * (uint8_t)(n - 1), 5);
}

static uint8_t staff_choose(uint16_t kind, uint8_t now)
{
    uint8_t i, n = now;

    screen_new(LOOK_DESK, THEME_NAVY);
    panel(72, 66, 144, 80, C_PAPER);
    for (i = 1; i != 7; ++i) {
        box(40 * i - 32, 8, 38, 40, C_ROW_1);
        face(staff(kind, i)->face, 40 * i - 33, 8);
    }
    ink = TINT_CYAN;
    px = T(kind - 9);
    py = T(kind - 8);
    letters(TABLE(kind - 7), 7);
    text(TABLE(TEXT_LABELS - 1));
    ink = TINT_WHITE;
    button(10, 175, 44);
    text_at(14, 177, TABLE(TEXT_ACCEPT) + 1, 6);
    exit_draw(216);
    staff_mark(now, TINT_YELLOW + 2);
    staff_draw(kind, n);
    screen_show();
    point_shape = POINT_CROSS;
    point_low = 0;
    for (;;) {
        if (!point_move())
            continue;
        if (point_y < 0x2A) {
            n = (uint8_t)(point_x - (point_x != 0)) / 40 + 1;
            if (n > 6)
                n = 1;
            staff_draw(kind, n);
        } else if (point_y >= 0xAA && point_x < 0x32) {
            staff_mark(now, 100);
            now = n;
            staff_mark(now, TINT_YELLOW + 2);
        } else if (point_y >= 0xAA && point_x >= 0xD2)
            return now;
    }
}

/* --- the menu ------------------------------------------------------------------------------------------- */

void *ui_deals(void)
{
    uint8_t what = offer, n;

    offer = 0;
    if (what == 1) {
        sale();
        return 0;
    }
    if (what == 2) {
        job();
        return 0;
    }
    for (;;) {
        screen_new(LOOK_DESK, THEME_NAVY);
        boxes(19, 6);
        text(TABLE(TEXT_MENU));
        screen_show();
        switch (box_ask(6)) {
        case 0:
            list_see(1);
            break;
        case 1:
            list_see(0);
            break;
        case 2:
            n = staff_choose(PHYSIOS, physio);
            if (n != physio) {
                physio = n;
                clear(treatment, SQUAD);
            }
            break;
        case 3:
            n = staff_choose(TRAINERS, trainer);
            if (n != trainer) {
                trainer = n;
                clear(training, SQUAD);
            }
            break;
        case 4:
            scout = staff_choose(SCOUTS, scout);
            break;
        default:
            return 0;
        }
    }
}
