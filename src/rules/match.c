/* A round of the league, and a round of the cup. */
#include <string.h>
#include "rules.h"

enum { ATTACK_HOME, ATTACK_AWAY, INJURY_HOME, INJURY_AWAY };

#define NOTHING 0x63


/* --- money ------------------------------------------------------------------------ */

static uint16_t word(uint16_t table)
{
    const uint8_t *t = TABLE(table);

    return t[0] | t[1] << 8;
}

static void accounts(club_t *c, uint8_t is_ours)
{
    uint8_t d = division - 1;

    money_add(c, (uint32_t)c->gate * T(0xDFE6 + d));
    money_take(c, strength.wages);
    money_take(c, word(0xDFEA + 2 * d));
    if (!is_ours) {
        money_take(c, word(0xE014 + 4 * d));
        money_take(c, word(0xE004 + 4 * d));
        if (money_take(c, word(0xDFF4 + 4 * d)))
            money_add(c, strength.wages);
    } else if (money_take(c, (uint32_t)staff(SCOUTS, scout)->wage + staff(PHYSIOS, physio)->wage
                          + staff(TRAINERS, trainer)->wage)) {
        events[4] = FIXED | EVENT_NEWS;
        news = 1;
    }
}

static uint16_t crowd(club_t *c, uint8_t fans, uint8_t foes)
{
    uint16_t n = MUL(strength.notoriety, fans) + MUL(strength.popularity, foes);

    return MUL(n / 20, (uint8_t)(20 - c->bad_run));
}

/* --- the scenes ------------------------------------------------------------------- */

static uint8_t *scene;          /* the scene being played */

static void attack(uint8_t who)
{
    side_t *us = side + who, *them = side + !who;
    uint8_t tries, p, shot;
    uint16_t a = us->line[ATT], b = them->line[DF];
    man_t *m;

    if (us->goals >= 7) {
        /* Fault: this is the scene of the home team for both. */
        *scene = 0x51;
        return;
    }
    *scene = 0x51 + who;
    if (b && (uint8_t)divide(MUL(a, 100), a + b) <= r100())
        return;
    for (tries = 5; ; ) {
        p = r20();
        m = man_of(us->club, p);
        if (m && m->position == ATT)
            break;
        if (!--tries)
            return;
    }
    shot = share(m->now[3], m->fitness);
    if (!shot)
        return;
    a = divide(MUL(shot, 100), shot + (uint8_t)them->line[GK]);
    if (a < 256 && r100() >= (uint8_t)a)
        return;
    ++us->goals;
    *scene = who ? p + 20 : p;
}

static void injury(uint8_t who)
{
    club_t *c = side[who].club;
    uint8_t p, i, was, fitness;
    man_t *m, *in;

    *scene = NOTHING;
    p = r20();
    m = man_of(c, p);
    if (!m)
        return;
    was = m->position;
    if (!was || was == SB)
        return;
    fitness = m->fitness - r20();
    fitness -= r20();
    m->fitness = fitness;
    for (i = 1; i <= SQUAD; ++i) {
        in = man_of(c, i);
        if (in && in->position == SB)
            break;
    }
    if (i <= SQUAD) {
        if (fitness < in->fitness) {
            in->position = was;
            m->position = NONE;
        }
    } else if (fitness >= FIT)
        return;
    else
        m->position = NONE;
    *scene = p + (who ? 0x3C : 0x28);
    if (side[who].team == ours)
        recent[(uint8_t)(p - 1)] |= 1;
}

/* The line in which the winner was most above the loser. */
static uint8_t lack(side_t *lost, side_t *won)
{
    uint8_t i, n, top = 0, line = 0;

    for (i = ATT; i; --i) {
        n = (uint8_t)won->line[i] >= (uint8_t)lost->line[i] ? (uint8_t)won->line[i] - (uint8_t)lost->line[i] : 0;
        if (n >= top) {
            top = n;
            line = i;
        }
    }
    return line;
}

static void match_play(void)
{
    uint8_t i, n, w;
    uint16_t gate, all;
    side_t *h = side, *a = side + 1;

    for (i = 0; i != 2; ++i) {
        side[i].team = pair[i];
        side[i].goals = 0;
        side[i].club = club_of(pair[i]);
    }
    losing_form = 1;
    strength_make(a->team);
    gate = crowd(a->club, 5, 18);
    a->club->gate = 0;
    /* Fault: the player's own staff costs nothing when he plays away. The club
     * pays the staff of the table. */
    accounts(a->club, 0);
    memcpy(a->line, strength.line, sizeof a->line);

    strength_make(h->team);
    gate += crowd(h->club, 13, 54);
    if (gate > h->club->capacity)
        gate = h->club->capacity;
    if (h->team == ours)
        our_gate = gate;
    h->club->gate = gate;
    accounts(h->club, h->team == ours);
    memcpy(h->line, strength.line, sizeof h->line);
    losing_form = 0;

    memset(match_plan, ATTACK_HOME, 12);
    for (i = 0; i != 2; ++i) {
        n = r12() - 1;
        match_plan[n] = INJURY_HOME + (r10() & 1);
    }
    all = a->line[MF] + h->line[MF];
    if (all)
        for (n = (uint8_t)(MUL(a->line[MF], 10) / all); n; --n) {
            i = r12() - 1;
            while (match_plan[i])
                if (++i == 12)
                    i = 0;
            match_plan[i] = ATTACK_AWAY;
        }
    for (i = 0; i != 12; ++i) {
        scene = AT(0x88F3) + i;
        w = match_plan[i];
        if (w < INJURY_HOME)
            attack(w);
        else
            injury(w - INJURY_HOME);
    }

    h->club->wants = a->club->wants = 0;
    h->club->goals += h->goals;
    a->club->against += h->goals;
    a->club->goals += a->goals;
    h->club->against += a->goals;
    if (h->goals == a->goals) {
        for (i = 0; i != 2; ++i) {
            side[i].club->bad_run = 0;
            ++side[i].club->drawn;
            ++side[i].club->points;
        }
        return;
    }
    w = h->goals < a->goals;
    h = side + w;
    a = side + !w;
    ++h->club->won;
    ++a->club->lost;
    h->club->points += 3;
    h->club->bad_run = 0;
    ++a->club->bad_run;
    a->club->wants = lack(a, h);
}

/* 1 when team b must be above team a. */
static uint8_t below(club_t *a, club_t *b)
{
    int16_t x, y;

    if (a->points != b->points)
        return a->points < b->points;
    x = (int16_t)a->goals - a->against;
    y = (int16_t)b->goals - b->against;
    if (x != y)
        return x < y;
    return a->won < b->won;
}

static void table_sort(void)
{
    uint8_t *list = division_list(), i, n, again;

    do {
        again = 0;
        for (i = 0; i != SQUAD - 1; ++i)
            if (below(club_of(list[i]), club_of(list[(uint8_t)(i + 1)]))) {
                n = list[i];
                list[i] = list[(uint8_t)(i + 1)];
                list[(uint8_t)(i + 1)] = n;
                again = 1;
            }
    } while (again);
}

static void club_ready(uint8_t team)
{
    if (team != ours) {
        club_prepare(team);
        team_choose(club_of(team));
    }
}

void *round_play(void)
{
    uint8_t n, *r = results;

    for (n = 1; n != 11; ++n) {
        round_pair(n);
        club_ready(pair[0]);
        club_ready(pair[1]);
        match_play();
        *r++ = pair[0];
        *r++ = side[0].goals;
        *r++ = pair[1];
        *r++ = side[1].goals;
        if (pair[0] == ours || pair[1] == ours) {
            home_team = pair[0];
            away_team = pair[1];
            memcpy(scenes, AT(0x88F3), 12);
            our_side = ours;
        }
    }
    ++round_no;
    table_sort();
    return 0;
}

/* --- the cup ---------------------------------------------------------------------- */

static uint8_t cup_goals(uint8_t team)
{
    uint8_t i, n, most;

    for (i = 0; AT(0x8870)[i] != team; )
        ++i;
    most = 6 - i / 20;
    do
        n = r10();
    while (n >= most);
    return n;
}

static void goals_show(uint8_t n, uint8_t code)
{
    uint8_t i;

    for (; n; --n) {
        do
            i = r12() - 1;
        while (scenes[i] == 1 || scenes[i] == 21);
        scenes[i] = code;
    }
}

void *cup_play(void)
{
    uint8_t n, i, a, b, *t = cup_teams, *r = results;

    clear(results, 128);
    cup_match = 1;
    cup_ours = 0;
    for (i = 1; i != 11; ++i)
        scenes[i] = 0x51 + (r10() & 1);
    scenes[0] = scenes[11] = 0x29;
    n = 0x40 >> cup_round;
    for (i = 0; i != n; ++i, t += 2, r += 4) {
        r[0] = t[0];
        r[2] = t[1];
        a = r[1] = cup_goals(t[0]);
        do
            b = cup_goals(t[1]);
        while (a == b);
        r[3] = b;
        cup_winner = cup_teams[i] = b < a ? r[0] : r[2];
        if (r[0] != ours && r[2] != ours)
            continue;
        our_side = ours;
        home_team = r[0];
        away_team = r[2];
        /* Fault: at home the goals of the two sides change places. */
        if (r[0] == ours) {
            goals_show(a, 21);
            goals_show(b, 1);
        } else {
            goals_show(b, 21);
            goals_show(a, 1);
        }
        cup_ours = 1;
    }
    M(0x8A97) = n;
    M(0x8A99) = cup_ours;
    ++cup_round;
    return 0;
}
