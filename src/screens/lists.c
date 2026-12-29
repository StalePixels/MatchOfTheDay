/* The screens that only show something: tables, matches, money, reports. */
#include "game.h"

static void team_print(uint8_t x, uint8_t team)
{
    px = x;
    letters((const uint8_t *)team_name(team), 16);
}

static void row_mark(uint8_t y)
{
    box(0, y - 1, 256, 9, TINT_DARK + 2);
}

/* Every second row is a little darker. */
static void rows_draw(uint8_t y, uint8_t n, uint8_t high)
{
    uint8_t i;

    for (i = 0; i != n; ++i, y += high)
        box(0, y - 1, 256, high, C_ROW_1 + (i & 1));
}

/* --- the division -------------------------------------------------------------------- */

#define TEXT_DIVISION 0xD48D
#define TEXT_HEAD     0xD49C

static void division_title(void)
{
    T(0xD49A) = '0' + division;
    ink = TINT_YELLOW;
    text(TABLE(TEXT_DIVISION));
}

#define COLUMNS 0x4E                    /* the first column of numbers */

void *see_table(void)
{
    uint8_t i, k, x, y, team, *v;

    screen_new(LOOK_DESK, THEME_GREEN);
    division_title();
    ink = TINT_CYAN;
    text(TABLE(TEXT_HEAD));
    rows_draw(0x18, 20, 8);
    for (i = 0, y = 0x18; i != SQUAD; ++i, y += 8) {
        team = division_list()[i];
        ink = TINT_WHITE;
        if (team == ours) {
            row_mark(y);
            ink = TINT_YELLOW;
        }
        py = y;
        team_print(0, team);
        v = &club_of(team)->won;
        number_at(COLUMNS, y, round_no);
        /* 18 pixels to a column, and 8 or 6 more around the goals */
        for (k = 1, x = COLUMNS; k != 7; ++k) {
            x += k == 4 ? 26 : k > 4 ? 24 : 18;
            number_at(x, y, *v++);
        }
    }
    fire_wait();
    return 0;
}

/* --- matches -------------------------------------------------------------------------------- */

static void pair_print(uint8_t y)
{
    py = y;
    team_print(0x18, pair[0]);
    px = 0x84;
    letter('V');
    team_print(0x96, pair[1]);
}

void *see_fixtures(void)
{
    uint8_t was = round_no, y, n;

    screen_new(LOOK_DESK, THEME_CYAN);
    ink = TINT_YELLOW;
    text(TABLE(0xD7CC));
    for (y = 0x10; y != 0xB0 && round_no != 38; y += 8, ++round_no) {
        for (n = 1; ; ++n) {
            round_pair(n);
            if (pair[0] == ours || pair[1] == ours)
                break;
        }
        ink = TINT_WHITE;
        if (y == 0x10) {
            row_mark(y);
            ink = TINT_YELLOW;
        }
        pair_print(y);
    }
    round_no = was;
    fire_wait();
    return 0;
}

#define TEXT_MOVES 0xCE1B
#define TEXT_OF    0xCE37
#define TEXT_FREE  0xCE3E
#define TEXT_SOLD  0xCE59

static void moves_see(void)
{
    uint8_t i, y, *p = moved;

    screen_new(LOOK_DESK, THEME_PAPER);
    shade = 0;
    ink = TINT_RED;
    text(TABLE(TEXT_MOVES));
    for (i = moves, y = 0x18; i; --i, y += 32, p += 5) {
        ink = TINT_RED;
        px = 0;
        py = y;
        name_print(man(p[0] | p[1] << 8));
        ink = TINT_DARK;
        text_down = y + 8;
        text(TABLE(TEXT_OF));
        team_print(px, p[2]);
        text_down = y + 16;
        text(TABLE(p[4] ? TEXT_SOLD : TEXT_FREE));
        team_print(px, p[3]);
        text_down = 0;
    }
    fire_wait();
}

void *see_matches(void)
{
    uint8_t n;

    screen_new(LOOK_DESK, THEME_PAPER);
    shade = 0;
    ink = TINT_RED;
    text(TABLE(0xD7D8));
    for (n = 1; n != 11; ++n) {
        round_pair(n);
        ink = pair[0] == ours || pair[1] == ours ? TINT_RED : TINT_DARK;
        pair_print(8 + 16 * n);
    }
    fire_wait();
    if (moves)
        moves_see();
    return 0;
}

/* --- results ------------------------------------------------------------------------------------ */

#define CUP_COUNTS 0xD3B1               /* matches of a round, by the round after it */
#define CUP_TITLES 0xD3BB

static void results_draw(const uint8_t *r, uint8_t n)
{
    uint8_t y = 0x10, high = cup_match ? 8 : 16;

    rows_draw(y, n, high);
    for (; n; --n, r += 4, y += high) {
        ink = TINT_WHITE;
        if (r[0] == ours || r[2] == ours) {
            row_mark(y);
            ink = TINT_YELLOW;
        }
        py = y;
        team_print(0, r[0]);
        number_at(0x46, y, r[1]);
        team_print(0x8C, r[2]);
        number_at(0xCE, y, r[3]);
    }
}

static void cup_title(void)
{
    const uint8_t *p = TABLE(CUP_TITLES) + 2 * cup_round;

    screen_new(LOOK_DESK, THEME_GREEN);
    ink = TINT_YELLOW;
    text(TABLE(p[0] | p[1] << 8));
}

void *see_results(void)
{
    if (!cup_match) {
        screen_new(LOOK_DESK, THEME_GREEN);
        division_title();
        results_draw(results, 10);
        fire_wait();
        return 0;
    }
    cup_title();
    results_draw(results, T(CUP_COUNTS + cup_round));
    fire_wait();
    if (cup_round == 2) {
        cup_title();
        results_draw(results + 64, 16);
        fire_wait();
    }
    return 0;
}

/* --- money ----------------------------------------------------------------------------------------- */

void *see_cash(void)
{
    uint32_t wages = 0;
    club_t *c = club_of(ours);
    uint8_t i;
    uint16_t v[4];
    const uint8_t *t = TABLE(0xDFEA) + 2 * (division - 1);
    man_t *m;

    for (i = 1; (m = man_of(c, i)) != 0; ++i)
        wages += m->wage;
    v[0] = staff(TRAINERS, trainer)->wage;
    v[1] = staff(PHYSIOS, physio)->wage;
    v[2] = staff(SCOUTS, scout)->wage;
    v[3] = t[0] | t[1] << 8;

    screen_new(LOOK_DESK, THEME_BLACK);
    boxes(25, 4);
    ink = TINT_CYAN;
    text(TABLE(0xD302));
    ink = TINT_WHITE;
    number_at(0x86, 0x28, wages);
    for (i = 0; i != 4; ++i) {
        number_at(0x86, i == 3 ? 0x50 : 0x30 + 8 * i, v[i]);
        wages += v[i];
    }
    ink = TINT_YELLOW;
    number_at(0x86, 0x60, wages);
    ink = TINT_WHITE;
    number_at(0x86, 0x78, c->capacity);
    number_at(0x86, 0x80, our_gate);
    number_at(0x86, 0x88, (uint32_t)our_gate * T(0xDFE6 + division - 1));
    ink = TINT_YELLOW;
    number_at(0x92, 0xA0, money_get(c->money));
    fire_wait();
    return 0;
}

/* --- the end of a season -------------------------------------------------------------------------------- */

void *see_season(void)
{
    const uint8_t *p = TABLE(0xCF01);
    uint8_t i, team;

    screen_new(LOOK_DESK, THEME_NAVY);
    ink = TINT_CYAN;
    text(TABLE(0xCE6E));
    for (i = 19; i; --i, p += 4) {
        team = M(p[0] | p[1] << 8);
        ink = team == ours ? TINT_YELLOW : TINT_WHITE;
        py = p[3];
        team_print(p[2], team);
    }
    fire_wait();
    return 0;
}

/* --- the scout ------------------------------------------------------------------------------------------------- */

#define MORALE_WORDS 0xD174             /* 6 words of 5 */

static void team_report(const uint8_t *r, uint8_t down)
{
    uint8_t i, k, w;

    panel(0, 18 + down, 200, 68, C_PAPER);
    text_down = down;
    ink = TINT_CYAN;
    text(TABLE(0xDA41));
    text_down = 0;
    ink = TINT_YELLOW;
    for (i = 0, k = 50; k < r[1] && i != 5; ++i)
        k += 10;
    letters(TABLE(MORALE_WORDS) + 5 * i, 5);
    py = 24 + down;
    team_print(0x36, r[0]);
    for (i = 0; i != 4; ++i) {
        w = r[(uint8_t)(2 + i)];
        if (!w)
            continue;
        k = 48 + 8 * i + down;
        box(0x38, k + 1, w, 2, TINT_GREEN + 1);
        box(0x38, k + 3, w, 2, TINT_GREEN + 3);
        box(0x38, k + 5, w, 2, TINT_GREEN + 5);
    }
}

static void men_found(const uint8_t *p, uint8_t price)
{
    uint8_t i, y;
    man_t *m;

    for (i = SQUAD, y = 0x10; i && *p; --i, y += 8, p += 2) {
        m = man(club_of(p[0])->men[(uint8_t)(p[1] - 1)]);
        ink = TINT_WHITE;
        py = y;
        team_print(0x48, p[0]);
        if (price) {
            ink = TINT_YELLOW;
            text_at(0xD0, y, (const uint8_t *)"@", 1);
            number_at(0xC8, y, MUL(m->wage, 10));
        }
        ink = TINT_CYAN;
        px = 0;
        py = y;
        name_print(m);
    }
}

void *see_report(void)
{
    screen_new(LOOK_DESK, THEME_NAVY);
    ink = TINT_YELLOW;
    if (scout_job == 1) {
        text(TABLE(0xDA18));
        team_report(report_ours, 0);
        team_report(report_next, 80);
    } else if (scout_job == 2) {
        text(TABLE(0xDB0A));
        men_found(free_men, 0);
    } else {
        text(TABLE(0xDB2C));
        men_found(signings, 1);
    }
    fire_wait();
    return 0;
}

/* --- lists of the player's men ------------------------------------------------------------------------------------ */

void *see_men(void)
{
    static const uint16_t titles[3] = { 0xD5F9, 0xD682, 0xD78A };
    uint8_t i;
    man_t *m;

    screen_new(LOOK_DESK, THEME_NAVY);
    ink = TINT_YELLOW;
    text(TABLE(titles[sees]));
    ink = TINT_WHITE;
    px = 0x63;
    py = 0x10;
    for (i = 1; (m = man_of(club_of(ours), i)) != 0; ++i)
        if (sees ? recent[(uint8_t)(i - 1)] & sees : m->fitness < FIT)
            name_print(m);
    fire_wait();
    return 0;
}
