/* The clubs and men of a season, and the changes at its end. */
#include <string.h>
#include "rules.h"

int8_t moved_up;                /* 1 up, -1 down, after season_end() */

static uint16_t man_free(void)
{
    uint16_t n;

    do
        n = chance() & 0x1FF;
    while (!(uint8_t)n || n > MEN);
    while (man(n)->taken == 1)
        if (++n > MEN)
            n = 1;
    return n;
}

/* A part of what is left of a total. */
static uint8_t part(uint8_t *left, uint8_t mask)
{
    uint8_t n;

    do
        n = r100() & mask;
    while (n >= *left);
    *left -= n;
    return n;
}

/* From the second number of a table's entry to below the first. */
static uint8_t between(const uint8_t *limits)
{
    uint8_t n, below = limits[0], from = limits[1];

    /* WORKAROUND(z88dk loop-pointer-not-restored): the plain form has limits[0] and
     * limits[1] in the condition. zsdcc comes back to the start of the loop with the
     * pointer still at limits[1]. */
    do
        n = r100() & 63;
    while (n >= below || n < from);
    return n;
}

static void man_make(man_t *m, uint8_t place)
{
    uint8_t d = division - 1, i, n, k;
    const uint8_t *t;
    uint16_t sum = 0;

    m->position = T(0xDF99 + place);

    t = TABLE(0xDFAE) + 4 * d;
    for (i = t[2]; i; --i)
        sum += r100();
    sum = MUL(sum, t[3]) + (t[0] | t[1] << 8);
    m->wage = (uint16_t)(sum / 10) * 10;

    t = TABLE(0xDFBE) + 3 * d;
    do
        n = r100() & t[2];
    while (n < t[0] || n >= t[1]);
    for (i = 3; i; --i)
        m->best[i] = part(&n, t[2]);
    m->best[0] = n;
    for (i = 4; i--; ) {
        k = m->best[i] / 3 + 1;
        do
            n = r100() & 31;
        while (n >= k);
        m->now[i] = m->best[i] - n;
    }

    m->notoriety = between(TABLE(0xDFCA) + 2 * d);
    m->popularity = between(TABLE(0xDFD2) + 2 * d);
    m->fitness = 90 + r10();
}

/* 0 when a or b is 0, else 24 bits. */
static void capacity_make(club_t *c)
{
    uint32_t n = MUL(strength.notoriety, 18) + (uint32_t)strength.popularity * 72;

    n &= 0xFFFFFF;
    /* Fault: a capacity above 60000 stays when its low byte is below 0x60. */
    if (n > 0xFFFF || ((uint8_t)(n >> 8) >= 0xEA && (uint8_t)n >= 0x60))
        n = 60000;
    c->capacity = (uint16_t)n;
}

static void club_make(uint8_t team)
{
    club_t *c = club_of(team);
    uint8_t i;
    uint16_t n;

    if (team != ours) {
        for (i = 1; i <= 16; ++i) {
            n = man_free();
            man(n)->taken = 1;
            c->men[(uint8_t)(i - 1)] = n;
            man_make(man(n), i);
        }
        for (; i <= SQUAD; ++i)
            c->men[(uint8_t)(i - 1)] = 0;
        strength_make(team);
        money_put(c->money, strength.wages * 5 + (money_get(season_money) >> 1));
    } else
        strength_make(team);
    capacity_make(c);
    clear(&c->won, 6);
    c->gate = 0;
    c->bad_run = c->wants = 0;
}

static void clubs_make(void)
{
    const uint8_t *t = TABLE(0xDFDE) + 2 * (division - 1), *list;
    uint16_t n = t[0] | t[1] << 8, base = n >> 1;
    uint8_t i;

    money_put(season_money, (uint32_t)(uint16_t)(base + MUL(r10(), n) / 10) * 100);
    list = division_list();
    for (i = 0; i != SQUAD; ++i)
        club_make(list[i]);
    for (n = 1; n <= MEN; ++n)
        man(n)->taken = 0;
}

/* The club records go to the teams of the division, in the order of its list. */
static void records_give(void)
{
    uint8_t i;
    const uint8_t *list = division_list();

    for (i = 1; i <= 80; ++i)
        team_name(i)[16] = 0;
    for (i = 1; i <= SQUAD; ++i)
        team_name(*list++)[16] = i;
}

static void calendar_reset(void)
{
    clear(events, 30);
    events[28] = FIXED | EVENT_MATCH;
    desk_day = 1;
    desk_weekday = desk_week = weekday = week = slot = 1;
    round_no = 0;
    M(0x8901) = 0;
    scout_job = scout_away = offer = offer_team = moves = 0;
    our_gate = 0;
    clear(for_sale, SQUAD);
}

void *career_reset(void)
{
    clear(treatment, 160);
    return 0;
}

void *game_new(void)
{
    uint8_t i;

    scout_job = 0;
    ours = 0;
    physio = trainer = scout = 1;
    career_reset();
    division = 4;
    for (i = 0; i != 80; ++i)
        AT(0x8870)[i] = i + 1;
    records_give();
    calendar_reset();
    clubs_make();
    highlights = 1;
    return 0;
}

static void change_places(uint8_t *down, uint8_t *up)
{
    uint8_t i, n;

    for (i = 3; i; --i) {
        n = *down;
        *down++ = *up;
        *up++ = n;
    }
}

void *season_end(void)
{
    static club_t keep;
    uint8_t i, old = division;
    man_t *m;
    club_t *c;

    for (i = 0; i != 60; i += 20)
        change_places(AT(0x8881) + i, AT(0x8884) + i);
    for (i = 0; AT(0x8870)[i] != ours; )
        ++i;
    division = i / 20 + 1;

    c = club_of(ours);
    for (i = 1; i <= SQUAD; ++i) {
        m = man_of(c, i);
        if (m)
            m->taken = 1;
    }
    memcpy(&keep, c, sizeof keep);
    records_give();
    memcpy(club_of(ours), &keep, sizeof keep);
    calendar_reset();
    clubs_make();

    moved_up = 0;
    if (division != old) {
        moved_up = division < old ? 1 : -1;
        club_of(ours)->capacity += moved_up > 0 ? 10000 : (uint16_t)-10000;
    }
    return 0;
}
