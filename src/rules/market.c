/* Men who change their club. */
#include <string.h>
#include "rules.h"

uint8_t wanted_limit;           /* the skill that a man must be above */

/* A man leaves a list of the player's men: the ones after him move up.
 * Fault: the last entry stays, and the first of the next list in memory is
 * cleared in its place. */
static void list_close(uint8_t *list, uint8_t place)
{
    list[(uint8_t)(place - 1)] = 0;
    if (place == SQUAD)
        return;
    for (; place != SQUAD; ++place)
        list[(uint8_t)(place - 1)] = list[place];
    list[SQUAD] = 0;
}

void our_man_leaves(uint8_t place)
{
    list_close(for_sale, place);
    list_close(treatment, place);
    list_close(training, place);
    list_close(recent, place);
}

/* The man at a place of one club leaves it, and the man of `looked_at` joins the
 * other. When that one is full, he is lost.
 * Fault: they are not the same man when the player sells one, because the market
 * has looked at others since. */
void move_man(uint8_t from, uint8_t to, uint8_t place)
{
    club_t *c = club_of(from);
    uint8_t i = place - 1;

    c->wants = 0;
    man(c->men[i])->position = NONE;
    for (; i != SQUAD - 1; ++i)
        c->men[i] = c->men[(uint8_t)(i + 1)];
    c->men[SQUAD - 1] = 0;
    c = club_of(to);
    c->wants = 0;
    i = men_count(c);
    if (i != SQUAD)
        c->men[i] = looked_at;
}

static void move_note(uint16_t n, uint8_t from, uint8_t to, uint8_t sold)
{
    uint8_t *p;

    if (moves != 5)
        ++moves;
    p = moved + 5 * (moves - 1);
    *p++ = (uint8_t)n;
    *p++ = (uint8_t)(n >> 8);
    *p++ = from;
    *p++ = to;
    *p = sold;
}

/* The line that a club lacks: its limit, and which skill it is. 0: none. */
static uint8_t limit_of(uint8_t team)
{
    uint8_t line = club_of(team)->wants & 15;
    uint16_t n;

    strength_make(team);
    if (!line || line > ATT)
        return 0;
    n = strength.line[line];
    /* Only the low byte of it counts. */
    wanted_limit = (uint8_t)(line == GK ? (n >> 1) + n : n >> 1);
    return line;
}

/* The club asks for one of the player's men. */
void market_ask(uint8_t team)
{
    club_t *c = club_of(ours);
    uint8_t line, i, a;
    uint16_t price;
    man_t *m;
    uint32_t money;

    if (asked || week >= NO_TRANSFERS)
        return;
    line = limit_of(team);
    if (!line)
        return;
    --line;
    strength_make(ours);
    for (i = SQUAD; i; --i) {
        if (!for_sale[(uint8_t)(i - 1)])
            continue;
        m = man_of(c, i);
        if (!m || m->position)
            continue;
        /* Fault: the limit counts in one of four cases only. In the others the
         * random number takes its place. */
        a = r10() & 3;
        if (!a)
            a = wanted_limit >> 1;
        if (a >= m->best[line])
            continue;
        looked_at = c->men[(uint8_t)(i - 1)];
        asked = 1;
        news = 3;
        events[4] = EVENT_NEWS;
        asked_man = c->men[(uint8_t)(i - 1)];
        asked_by = team;
        our_man_leaves(i);
        move_note(asked_man, ours, team, 0);
        move_man(ours, team, i);
        return;
    }
    for (i = SQUAD; i; --i) {
        m = man_of(c, i);
        if (!m || wanted_limit >= m->best[line])
            continue;
        looked_at = c->men[(uint8_t)(i - 1)];
        price = MUL(m->wage, 13);
        M16(0x89D3) = price;
        money = money_get(club_of(team)->money) >> 3;
        if (money < price)
            continue;
        asked = offer = 1;
        events[4] = EVENT_OFFER;
        M(0x89CD) = i;
        asked_by = team;
        return;
    }
}

/* 1 when the man would come: he is worth more than he feels. */
static uint8_t man_willing(man_t *m)
{
    return m->morale / 22 < divide(MUL(m->notoriety, 10), strength.notoriety);
}

void market_look(uint8_t team)
{
    club_t *c;
    uint8_t line, t, i, other;
    man_t *m;

    if (week >= NO_TRANSFERS)
        return;
    line = limit_of(team);
    if (!line)
        return;
    --line;
    for (t = SQUAD; t; --t) {
        other = team_of_record(t);
        if (other == team || other == ours)
            continue;
        c = club_of(other);
        if (!(c->wants & LEAVES))
            continue;
        strength_make(other);
        for (i = SQUAD; i; --i) {
            m = man_of(c, i);
            if (!m || m->position || (uint8_t)(wanted_limit >> 1) >= m->best[line])
                continue;
            looked_at = c->men[(uint8_t)(i - 1)];
            if (!man_willing(m))
                continue;
            if (moves != 5)
                move_note(c->men[(uint8_t)(i - 1)], other, team, 0);
            move_man(other, team, i);
            return;
        }
    }
    for (t = SQUAD; t; --t) {
        other = team_of_record(t);
        if (other == team || other == ours)
            continue;
        c = club_of(other);
        if (!(c->wants & SELLS))
            continue;
        for (i = SQUAD; i; --i) {
            uint16_t price;
            club_t *buyer = club_of(team);

            m = man_of(c, i);
            if (!m || wanted_limit >= m->best[line])
                continue;
            looked_at = c->men[(uint8_t)(i - 1)];
            price = MUL(m->wage, m->position ? 13 : 10);
            M16(0x89D3) = price;
            if (money_get(buyer->money) >> 3 < price)
                continue;
            money_take(buyer, price);
            money_add(c, price);
            if (moves != 5)
                move_note(c->men[(uint8_t)(i - 1)], other, team, 1);
            move_man(other, team, i);
            return;
        }
    }
}

void *market_week(void)
{
    uint8_t i, team;

    asked = moves = 0;
    for (i = 0; i != SQUAD; ++i) {
        team = division_list()[i];
        if (team == ours)
            continue;
        market_ask(team);
        market_look(team);
    }
    return 0;
}

/* --- the scout --------------------------------------------------------------------- */

static void report(uint8_t *to, uint8_t team)
{
    uint8_t i;

    strength_make(team);
    *to++ = team;
    *to++ = (uint8_t)strength.morale;
    for (i = GK; i != SB; ++i)
        *to++ = (uint8_t)(divide(strength.line[i], SCOUT_WEIGHTS[(uint8_t)(5 - i)]) * 2);
}

static uint8_t *found;
static uint8_t found_count;

static void find(uint8_t team, uint8_t place)
{
    if (found_count == SQUAD)
        return;
    *found++ = team;
    *found++ = place;
    ++found_count;
}

void *scout_reports(void)
{
    uint8_t k, i, team;
    club_t *c;
    man_t *m;

    if (!scout_away || --scout_away)
        return 0;
    if (scout_job == 1) {
        report(report_ours, ours);
        team = next_opponent();
        team_choose(club_of(team));
        report(report_next, team);
        return 0;
    }
    found = scout_job == 2 ? free_men : signings;
    clear(found, 40);
    found_count = 0;
    for (k = 0; k != SQUAD; ++k) {
        team = division_list()[k];
        if (team == ours)
            continue;
        c = club_of(team);
        if (!(c->wants & (scout_job == 2 ? LEAVES : SELLS)))
            continue;
        if (scout_job == 2)
            strength_make(team);
        for (i = SQUAD; i; --i) {
            m = man_of(c, i);
            if (!m)
                continue;
            if (scout_job == 2) {
                if (m->position)
                    continue;
                looked_at = c->men[(uint8_t)(i - 1)];
                if (man_willing(m))
                    find(team, i);
            } else if (m->position == wanted_position && wanted_skill < m->best[(uint8_t)(wanted_position - 1)])
                find(team, i);
        }
    }
    return 0;
}

/* --- the player buys and sells --------------------------------------------------------- */

/* market_place is a place in the list of the scout, from 0. market_paid: the list
 * is `signings`, and the man has a price. Returns 0, or 1: 20 men already. 2: too
 * little money. */
void *market_buy(void)
{
    uint8_t *list = market_paid ? signings : free_men, *p = list + 2 * market_place;
    club_t *c = club_of(ours);
    uint32_t money;

    looked_at = club_of(p[0])->men[(uint8_t)(p[1] - 1)];
    if (men_count(c) == SQUAD)
        return (void *)1;
    if (market_paid) {
        market_price = MUL(man_of(club_of(p[0]), p[1])->wage, 10);
        money = money_get(c->money) - market_price;
        if (money & 0x800000)
            return (void *)2;
        /* Fault: the other club does not get the money. */
        money_put(c->money, money);
    }
    move_man(p[0], ours, p[1]);
    memmove(p, p + 2, 2 * (SQUAD - 1 - market_place));
    list[38] = list[39] = 0;
    return 0;
}

/* The man that asked_by wants is sold. */
void *market_sell(void)
{
    uint8_t place = M(0x89CD);
    club_t *c = club_of(asked_by);

    our_man_leaves(place);
    move_man(ours, asked_by, place);
    if (money_take(c, market_price))
        money_add(c, market_price);
    money_add(club_of(ours), market_price);
    return 0;
}
