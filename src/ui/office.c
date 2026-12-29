/* The office: the physio, the trainer, the scout and the chairman. */
#include <string.h>
#include "game.h"
#include "ui/office.h"

#define FACE_X 96
#define FACE_Y 48
#define TEXT_Y 128

static uint8_t looks[5];                /* the face that shows */
static uint8_t mouth, eyes;             /* what of it moves */

/* --- what moves ---------------------------------------------------------------------- */

static struct {
    uint8_t eyes_in, eyes_at, toy_in, toy_at, line_in, line_at, cursor_in, cursor;
    uint8_t talk_in, talk_at, talk_left;
} m;

static void moves_start(void)
{
    memset(&m, 0, sizeof m);
    m.eyes_in = m.toy_in = m.line_in = m.talk_in = 1;
    m.cursor_in = 20;
}

static void eyes_show(void)
{
    picture(PIC_FACE_EYES, 7 * eyes, 7, FACE_X, FACE_Y + 17);
    picture(PIC_FACE_NOSE, 4 * looks[3], 4, FACE_X + 16, FACE_Y + 23);
}

/* One fiftieth of a second. */
static void moves_step(void)
{
    uint8_t n;

    if (!--m.eyes_in) {
        n = BLINKS[m.eyes_at];
        if (++m.eyes_at == 30)
            m.eyes_at = 0;
        m.eyes_in = n == 1 ? 50 : 5;
        eyes = looks[1] >= 4 ? n + 3 : n;
        eyes_show();
    }
    if (m.talk_left && !--m.talk_in) {
        m.talk_in = 8;
        --m.talk_left;
        mouth = MOUTHS[m.talk_at];
        if (++m.talk_at == 20)
            m.talk_at = 0;
        if (!m.talk_left)
            mouth = 1;
        picture(PIC_FACE_MOUTH, 3 * mouth, 3, FACE_X + 16, FACE_Y + 30);
    }
    if (!--m.cursor_in) {
        m.cursor_in = 20;
        m.cursor ^= 1;
        box(163, 85, 2, 2, m.cursor ? 254 : 255);
    }
    if (!--m.line_in) {
        n = LINES[m.line_at];
        if (++m.line_at == 14)
            m.line_at = 0;
        m.line_in = n == 1 ? 255 : 7;
        picture(PIC_PICTURE_SCREEN, 5 * (n - 1), 5, 216, 90);
    }
    if (!--m.toy_in) {
        m.toy_in = 10;
        n = 18 * (SWINGS[m.toy_at] - 1);
        m.toy_at = (m.toy_at + 1) & 3;
        picture(PIC_PICTURE_TOY, n, 9, 80, 114);
        picture(PIC_PICTURE_TOY, n + 9, 9, 96, 114);
    }
}

static uint8_t office_move(void)
{
    uint8_t i, f = point_move();

    for (i = steps; i; --i)
        moves_step();
    return f;
}

/* --- the scene --------------------------------------------------------------------------- */

/* Colours that tools/art/palette.py keeps for the window. */
#define C_BUSH 232                      /* 8 */
#define C_SUN  240                      /* 3 for the morning, 3 for 11 o'clock */

/* The sun is there in the first two slots of a day. There is snow in weeks 16 to 19. */
static void window_colours(void)
{
    static const uint8_t snow[8] = { 7, 7, 6, 6, 5, 4, 2, 1 };
    uint8_t i;

    if (slot < 3)
        for (i = 0; i != 3; ++i)
            colour_next(C_SUN + 3 * (slot - 1) + i, 7, 7, 3);
    if (week >= 16 && week < 20)
        for (i = 0; i != 8; ++i)
            colour_next(C_BUSH + i, snow[i], snow[i], i < 5 ? 7 : snow[i] + 1);
}

void office_new(const uint8_t *who)
{
    memcpy(looks, who, 5);
    screen_new(LOOK_OFFICE, 0);
    window_colours();
    scene(PAGE_OFFICE, 4);
    office_clear();
    face(looks, FACE_X, FACE_Y);
    moves_start();
}

void office_clear(void)
{
    box(0, TEXT_Y, 256, 64, BLACK);
}

uint8_t office_ask(void)
{
    point_shape = POINT_CROSS;
    point_low = 128;
    if (point_y < 128)
        point_y = 128;
    while (!office_move())
        ;
    return (uint8_t)(point_y - 120) / 10;
}

/* He says a text, over what is there. */
static void office_talk_on(uint16_t t)
{
    ink = TINT_WHITE;
    text(TABLE(t));
    button(190, 183, 66);
    text(TABLE(0xDC05));
    m.talk_left = 20;
    m.talk_in = 1;
    point_shape = POINT_NONE;
    while (!office_move())
        ;
}

void office_talk(uint16_t t)
{
    office_clear();
    office_talk_on(t);
}

/* The scene comes with a menu, or a menu comes in the scene that is there. */
static uint8_t there;

static uint8_t menu(uint16_t list, uint8_t who, uint16_t t)
{
    if (!there) {
        office_new(staff(list, who)->face);
        ink = TINT_WHITE;
        text(TABLE(t));
        screen_show();
        there = 1;
    } else {
        office_clear();
        ink = TINT_WHITE;
        text(TABLE(t));
    }
    return office_ask();
}

/* --- physio and trainer --------------------------------------------------------------------- */

#define TEXT_PHYSIO  0xD559
#define TEXT_ALL_FIT 0xD5CD
#define TEXT_NO_INJURY 0xD657
#define TEXT_TRAINER 0xD69F
#define TEXT_NO_LOSS 0xD75E

static uint8_t any_unfit(void)
{
    uint8_t i;
    man_t *p;

    for (i = 1; (p = man_of(club_of(ours), i)) != 0; ++i)
        if (p->fitness < FIT)
            return 1;
    return 0;
}

static uint8_t any_recent(uint8_t bit)
{
    uint8_t i;

    for (i = 0; i != SQUAD; ++i)
        if (recent[i] & bit)
            return 1;
    return 0;
}

static void men_see(uint8_t what)
{
    sees = what;
    SCREEN(see_men);
    there = 0;
}

static void schedule_see(uint8_t what)
{
    sees = what;
    SCREEN(see_schedule);
    there = 0;
}

void *office_physio(void)
{
    there = 0;
    for (;;)
        switch (menu(PHYSIOS, physio, TEXT_PHYSIO)) {
        case 1:
            if (any_unfit())
                men_see(0);
            else
                office_talk(TEXT_ALL_FIT);
            break;
        case 2:
            schedule_see(0);
            break;
        case 3:
            if (any_recent(1))
                men_see(1);
            else
                office_talk(TEXT_NO_INJURY);
            break;
        case 4:
            return 0;
        }
}

void *office_trainer(void)
{
    there = 0;
    for (;;)
        switch (menu(TRAINERS, trainer, TEXT_TRAINER)) {
        case 1:
            schedule_see(1);
            break;
        case 2:
            if (any_recent(2))
                men_see(2);
            else
                office_talk(TEXT_NO_LOSS);
            break;
        case 3:
            return 0;
        }
}

/* --- the scout -------------------------------------------------------------------------------- */

#define TEXT_SCOUT    0xD999
#define TEXT_AWAY     0xDAAD
#define TEXT_YES      0xDA8B
#define TEXT_POSITION 0xDACC
#define TEXT_CLOSED   0xDB51

void *office_scout(void)
{
    uint8_t n, k;

    there = 0;
    if (scout_away) {
        screen_new(LOOK_DESK, THEME_BLACK);
        text(TABLE(TEXT_AWAY));
        fire_wait();
        return 0;
    }
    for (;;) {
        n = menu(SCOUTS, scout, TEXT_SCOUT);
        if (n == 5)
            return 0;
        if (n == 4) {
            if (scout_job) {
                SCREEN(see_report);
                there = 0;
            }
            continue;
        }
        if (!n || n > 5)
            continue;
        if (n != 1 && week >= NO_TRANSFERS) {
            office_talk(TEXT_CLOSED);
            continue;
        }
        if (n == 3) {
            office_clear();
            ink = TINT_WHITE;
            text(TABLE(TEXT_POSITION));
            do
                k = office_ask() - 1;
            while (k >= 4);
            ++k;
            RULE(our_strength);
            wanted_position = k;
            n = (uint8_t)our_line[k];
            wanted_skill = n - (n >> 2);
            n = 3;
        }
        scout_job = n;
        RULE(scout_send);
        office_talk(TEXT_YES);
        return 0;
    }
}

/* --- the chairman ------------------------------------------------------------------------------- */

#define FACE_CHAIRMAN 0xD102
#define TEXT_MONEY    0xCFB4
#define TEXT_LOSSES   0xD038
#define TEXT_GONE     0xD0C5

void office_news(void)
{
    uint8_t what = news;

    office_new(TABLE(FACE_CHAIRMAN));
    screen_show();
    if (what == 1 || what == 2) {
        office_talk(what == 1 ? TEXT_MONEY : TEXT_LOSSES);
        restart = 1;
        return;
    }
    office_clear();
    ink = TINT_YELLOW;
    px = 0xC0;
    py = 0x8A;
    name_print(man(asked_man));
    text_at(0x8A, 0x94, (const uint8_t *)team_name(asked_by), 16);
    office_talk_on(TEXT_GONE);
}
