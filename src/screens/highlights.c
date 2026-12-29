/* The highlights of a match: the studio, and 12 scenes on half a pitch. */
#include <string.h>
#include "game.h"
#include "bank.h"

/* Addresses of the original's second part. */
#define TALK_WELCOME   0xE347
#define TALK_FEATURING 0xE37C
#define TALK_FIRST     0xE3C0
#define TALK_BACK      0xE417
#define TALK_SECOND    0xE754
#define TALK_END       0xE7A2
#define TALK_RESULTS   0xEA5D
#define TALK_EVENING   0xEA9F
#define TALK_CUP       0xEAD2
#define TALK_FINAL     0xEAF4
#define TALK_CUP_RESULTS 0xEBA3
#define ROUND_NAMES    0xEB15           /* a text for each round from 1 */
#define HALF_LEADS     0xE317           /* comments, by the score */
#define HALF_EVEN      0xE327
#define END_LEADS      0xE32F
#define END_EVEN       0xE33F
#define LIPS           0xDFAD           /* 16 steps of a mouth */
#define MEN_RECORDS    0xEBF8           /* 9 of 33 bytes; the last says whose man:
                                           0 the ball, 1 attacks, 2 defends, 3 the keeper */
#define SCENE_INDEX    0xED24           /* 9 scripts for each of 20 scenes */
#define WAYS_BACK      0xDC9D           /* the ways of a pitch that is turned */

static uint8_t high(uint16_t a)
{
    a -= 0xC000;
    window(PAGE_HIGH + (a >> 13));
    return WINDOW[a & 0x1FFF];
}

static uint16_t high_word(uint16_t a)
{
    uint8_t n = high(a);

    return n | (uint16_t)high(a + 1) << 8;
}

static uint8_t goals[2];                /* home, away: those that were shown */

/* --- the studio -------------------------------------------------------------------------- */

#define HOST  0
#define GUEST 1

BANK_ARRAY(uint8_t, line, 160);

/* A text to `line`, with the names of teams in place of the 16 X. `who` is the first
 * name, and a second one is the visitors. The first of two names is at the right of its
 * field. */
static void talk_print(uint16_t t, uint8_t who)
{
    uint8_t n = 0, c, i, k, two = t == TALK_FEATURING;
    const char *name;

    do {
        c = high(t++);
        line[n++] = c;
    } while (c != 255 || n == 1);
    for (i = 1; i < n; ++i) {
        if (line[i] != 'X' || line[i + 1] != 'X')
            continue;
        name = team_name(who);
        memset(line + i, ' ', 16);
        for (k = 16; name[(uint8_t)(k - 1)] == ' '; )
            --k;
        memcpy(line + i + (two ? 16 - k : 0), name, k);
        i += 15;
        two = 0;
        who = away_team;
    }
    text(line);
}

static void talk_clear(void)
{
    box(0, 128, 256, 64, BLACK);
}

static void studio_new(void)
{
    screen_new(LOOK_STUDIO, 0);
    scene(PAGE_STUDIO, 4);
    talk_clear();
}

static void talk(uint8_t who)
{
    uint8_t i, n;

    for (i = 0; i != 16; ++i) {
        n = high(LIPS + i) - 1;
        if (who == HOST)
            picture(PIC_TALK_HOST, 4 * n, 4, 200, 41);
        else
            picture(PIC_TALK_GUEST, 4 * n, 4, 48, 41);
        wait50(10);
    }
}

/* --- the men --------------------------------------------------------------------------------- */

typedef struct {
    uint8_t on, x, y, to_x, to_y;
    uint8_t was_x, was_y;               /* before this pass */
    uint8_t dx, dy;
    int16_t error;
    uint8_t way, speed, there, leg, leg_in, whose;
    uint16_t next;                      /* the script goes on here */
} runner_t;

#define MEN_ON 9
#define BALL   8                        /* its way */
#define TOP    24                       /* a place 24 is the first line */

BANK_ARRAY(runner_t, men, MEN_ON);
static uint8_t turned, attackers;       /* the colours of the side that attacks */

/* Colours: the kit of the player's team, that of the other, white. */
#define KIT_OTHER 0
#define KIT_OURS  1
#define KIT_WHITE 2
#define KIT_SHADE 3
#define FIRST_PATTERN 16

static void run_next(runner_t *r)
{
    uint8_t n = high(r->next);

    r->way = turned ? high(WAYS_BACK + n) : n;
    r->to_x = high(r->next + 1);
    n = high(r->next + 2);
    r->to_y = turned ? 0xD4 - n : n;
    r->speed = high(r->next + 3);
    r->next += 4;
    r->there = 0;
    r->dx = r->to_x > r->x ? r->to_x - r->x : r->x - r->to_x;
    r->dy = r->to_y > r->y ? r->to_y - r->y : r->y - r->to_y;
    r->error = r->dy ? 0 : -1;
}

static void men_start(uint8_t n)
{
    uint8_t i, y;
    uint16_t p = SCENE_INDEX + 18 * (uint16_t)(n - 1), s;
    runner_t *r = men;

    for (i = 0; i != MEN_ON; ++i, p += 2, ++r) {
        s = high_word(p);
        r->on = high(s) != 255;
        if (!r->on)
            continue;
        r->x = r->was_x = high(s);
        y = high(s + 1);
        r->y = r->was_y = turned ? 0xD4 - y : y;
        r->next = s + 2;
        r->whose = high(MEN_RECORDS + 33 * (uint16_t)i + 32);
        r->leg = 0;
        r->leg_in = (i & 3) + 1;
        run_next(r);
    }
}

/* One pass: 2 fiftieths of a second. Returns 1 when the scene is over. */
static uint8_t men_pass(void)
{
    uint8_t i, n;
    runner_t *r = men;

    for (i = MEN_ON; i; --i, ++r) {
        if (!r->on)
            continue;
        r->was_x = r->x;
        r->was_y = r->y;
        if (r->there) {
            n = high(r->next);
            if (n == 0xFE) {
                ++r->next;
                run_next(r);
            } else if (n == 0xFC) {
                r->on = 0;
                continue;
            } else if (n == 0xFB)
                return 1;
        }
        for (n = r->speed + 1; n; --n) {
            if (r->x == r->to_x && r->y == r->to_y) {
                r->there = 1;
                break;
            }
            if (r->error >= 0) {
                r->y += r->to_y > r->y ? 1 : -1;
                r->error -= r->dx;
            } else {
                r->x += r->to_x > r->x ? 1 : -1;
                r->error += r->dy;
            }
        }
        if (!r->there && r->whose && !--r->leg_in) {
            r->leg_in = 5;
            r->leg ^= 1;
        }
    }
    return 0;
}

/* Where they are now, or half way to it. */
static void men_draw(uint8_t half)
{
    uint8_t i, x, y, n, kit, at;
    runner_t *r = men;

    for (i = 0; i != MEN_ON; ++i, ++r) {
        at = r->way == BALL ? 1 : 2 + i;
        if (!r->on) {
            sprite(at, 0, 0, 1, 0);
            sprite(at + 16, 0, 0, 1, 0);
            continue;
        }
        x = r->x;
        y = r->y;
        if (half) {
            x = ((uint16_t)x + r->was_x) >> 1;
            y = ((uint16_t)y + r->was_y) >> 1;
        }
        y -= TOP;
        n = FIRST_PATTERN + 2 * r->way + (r->way == BALL ? 0 : r->leg);
        kit = r->whose == 1 ? attackers : r->whose == 2 ? !attackers : KIT_WHITE;
        sprite(at, x, y, r->way == BALL ? 0 : kit << 4, n);
        sprite(at + 16, x + 1, y + 2, r->way == BALL ? 0x10 : KIT_SHADE << 4, n);
    }
}

/* --- a scene ------------------------------------------------------------------------------------- */

/* Dark letters on yellow, white ones on magenta. */
static void strip_ink(uint8_t yellow)
{
    ink = yellow ? TINT_DARK : TINT_WHITE;
    shade = yellow ? 0 : SHADE;
}

static void score_print(void)
{
    uint8_t mine = home_team == our_side;

    box(104, 182, 8, 8, mine ? TINT_YELLOW + 3 : TINT_MAGENTA + 3);
    box(248, 182, 8, 8, mine ? TINT_MAGENTA + 3 : TINT_YELLOW + 3);
    strip_ink(mine);
    text_at(104, 182, 0, 0);
    letter('0' + goals[0]);
    strip_ink(!mine);
    text_at(248, 182, 0, 0);
    letter('0' + goals[1]);
}

static void strip(uint8_t x, uint8_t team, uint8_t c)
{
    strip_ink(c == TINT_YELLOW);
    box(x, 179, 112, 1, c);
    box(x, 180, 112, 10, c + 3);
    box(x, 190, 112, 1, c + 6);
    text_at(x + 2, 182, (const uint8_t *)team_name(team), 16);
}

static void scene_play(uint8_t n)
{
    uint8_t half = 0, over = 0, i;

    screen_new(LOOK_PITCH, 0);
    scene(turned ? PAGE_PITCH_2 : PAGE_PITCH, 6);
    box(0, 176, 256, 16, BLACK);
    i = home_team == our_side;
    strip(0, home_team, i ? TINT_YELLOW : TINT_MAGENTA);
    strip(144, away_team, i ? TINT_MAGENTA : TINT_YELLOW);
    score_print();
    men_start(n);
    screen_show();
    while (!over) {
        for (i = steps; i && !over; --i) {
            if (!half)
                over = men_pass();
            half ^= 1;
        }
        men_draw(half);
        frame();
    }
    for (i = 1; i != 32; ++i)
        sprite(i, 0, 0, 1, 0);
}

/* 6 of the 12 scenes. In the first half the home team plays up. */
static void half_play(uint8_t second)
{
    uint8_t i, code, away;
    const uint8_t *p = scenes + (second ? 6 : 0);

    for (i = 6; i; --i) {
        code = *p++;
        away = code == 0x52 || (code > 20 && code <= 40);
        if (!code || (code > 40 && code != 0x51 && code != 0x52))
            continue;
        turned = away != second;
        /* the player's team has the yellow kit */
        attackers = (away ? away_team : home_team) == our_side ? KIT_OURS : KIT_OTHER;
        scene_play((code > 40 ? 11 : 1) + r10() % 10);
        if (code <= 40) {
            ++goals[away];
            score_print();
        }
        wait50(12);
    }
}

/* The comment of the guest. */
static void comment(uint16_t leads, uint16_t even)
{
    uint8_t n = (uint8_t)chance(), who = home_team, first;
    uint16_t t;

    if (goals[0] == goals[1])
        t = high_word(even + 2 * (n & 3));
    else {
        /* Fault: at half time the first comment always comes. */
        n = leads == HALF_LEADS ? 0 : n & 7;
        t = high_word(leads + 2 * n);
        first = goals[0] > goals[1] ? home_team : away_team;
        who = first == home_team ? away_team : home_team;
        /* these speak of the winners, the others of the losers */
        if (t == 0xE43F || t == 0xE558 || t == 0xE7DA)
            who = first;
    }
    talk_print(t, who);
}

void *see_highlights(void)
{
    uint8_t i;

    for (i = 0; i != 8; ++i) {
        pattern(FIRST_PATTERN + 2 * i, PIC_PLAYER_WAY0 + i, 0, 0, 10);
        pattern(FIRST_PATTERN + 2 * i + 1, PIC_PLAYER_WAY0 + i, 10, 0, 10);
    }
    pattern(FIRST_PATTERN + 2 * BALL, PIC_PLAYER_BALL, 0, 0, 10);
    goals[0] = goals[1] = 0;

    studio_new();
    if (cup_match) {
        i = cup_round - 1;              /* the round that was played */
        talk_print(TALK_EVENING, 0);
        screen_show();
        talk(HOST);
        talk_clear();
        talk_print(i == 6 ? TALK_FINAL : TALK_CUP, 0);
        talk_print(high_word(ROUND_NAMES + 2 * i), 0);
        talk_print(TALK_FEATURING, home_team);
    } else {
        talk_print(TALK_WELCOME, 0);
        talk_print(TALK_FEATURING, home_team);
        screen_show();
    }
    talk(HOST);
    talk_clear();
    talk_print(TALK_FIRST, 0);
    talk(HOST);
    half_play(0);

    studio_new();
    talk_print(TALK_BACK, 0);
    screen_show();
    talk(HOST);
    talk_clear();
    comment(HALF_LEADS, HALF_EVEN);
    talk(GUEST);
    talk_clear();
    talk_print(TALK_SECOND, 0);
    talk(HOST);
    half_play(1);

    studio_new();
    talk_print(TALK_END, 0);
    screen_show();
    talk(HOST);
    talk_clear();
    comment(END_LEADS, END_EVEN);
    talk(GUEST);
    talk_clear();
    talk_print(cup_match ? TALK_CUP_RESULTS : TALK_RESULTS, 0);
    talk(HOST);
    return 0;
}
