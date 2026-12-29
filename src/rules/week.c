/* The time at the desk: a slot, a day, and what the clubs think after a round. */
#include <string.h>
#include "rules.h"

/* The team that plays the player's next match. */
uint8_t next_opponent(void)
{
    uint8_t n = 1;

    for (;; ++n) {
        round_pair(n);
        if (pair[0] == ours)
            return pair[1];
        if (pair[1] == ours)
            return pair[0];
    }
}

/* --- a day ------------------------------------------------------------------------- */

static void care_day(void)
{
    uint8_t i;
    man_t *m;

    for (i = 0; i != SQUAD; ++i) {
        if (!treatment[i] || --treatment[i])
            continue;
        m = man_of(club_of(ours), i + 1);
        if (m && m->fitness != 100 && ++m->fitness != 100)
            treatment[i] = staff(PHYSIOS, physio)->days;
    }
}

static void lesson_day(void)
{
    uint8_t i, v, k;
    man_t *m;

    for (i = 0; i != SQUAD; ++i) {
        v = training[i];
        if (!(v & 7))
            continue;
        --v;
        v &= 0x3F;
        if (!(v & 7)) {
            m = man_of(club_of(ours), i + 1);
            k = (v >> 3) - 1;
            if (!m) {
                training[i] = 0;
                continue;
            }
            if (m->now[k] != m->best[k])
                ++m->now[k];
            v = m->now[k] == m->best[k] ? 0 : v | staff(TRAINERS, trainer)->days;
        }
        training[i] = v;
    }
}

static void cup_draw(void)
{
    uint8_t i;

    M(0x8A97) = cup_week = 0;
    cup_round = 1;
    memcpy(cup_teams, AT(0x8870), 64);
    for (i = 0; i != 64; ++i)
        if (cup_teams[i] == ours)
            return;
    cup_teams[63] = ours;
}

static void day_next(void)
{
    if (++weekday == 7) {
        weekday = 1;
        ++week;
    }
    if (week == 19 && weekday == 1)
        cup_draw();
    memmove(events, events + 5, 25);
    clear(events + 25, 5);
    if (weekday == 1)
        events[28] = FIXED | EVENT_MATCH;
    else if (weekday == 4 && week >= 19 && week < 30 && (cup_week ^= 1))
        events[29] = FIXED | EVENT_MATCH;
    desk_weekday = weekday;
    desk_week = week;
    care_day();
    lesson_day();
    slot = 1;
}

void *slot_done(void)
{
    uint8_t day = 0;

    if (week >= NO_TRANSFERS)
        clear(free_men, 80);
    if (++slot == 6) {
        day_next();
        day = 1;
    }
    if (slot != 5 || weekday != 6)
        offer = 0;
    return (void *)(uintptr_t)(week == 39 ? 2 : day);
}

/* The scout is away for 5 slots. His visit goes in the first free slot from the
 * same one of tomorrow on. */
void *scout_send(void)
{
    uint8_t *e = events + 4 + slot, i;

    scout_away = 5;
    for (i = 5; i; --i, ++e)
        if (!*e) {
            *e = EVENT_SCOUT;
            break;
        }
    return 0;
}

void *job_take(void)
{
    clear(treatment, 176);
    scout_job = 0;
    ours = offer_team;
    our_gate = club_of(ours)->gate;
    return 0;
}

/* --- after a round -------------------------------------------------------------------- */

static void man_tires(man_t *m)
{
    if (m->fitness > 90 && !(r10() & 3))
        m->fitness -= (r10() & 3) + 1;
}

static void club_thinks(uint8_t team)
{
    club_t *c = club_of(team);
    uint8_t i;
    uint16_t leavers = 0;
    uint32_t in, out;
    man_t *m;

    strength_make(team);
    if (c->bad_run >= 9) {
        c->bad_run = 0;
        if (team == ours) {
            events[4] = FIXED | EVENT_NEWS;
            news = 2;
        } else {
            offer_team = team;
            if (!(events[4] & FIXED)) {
                offer = 2;
                events[4] = EVENT_OFFER;
            }
        }
        return;
    }
    if (week >= NO_TRANSFERS) {
        c->wants = 0;
        return;
    }
    in = (uint32_t)MUL(strength.notoriety, 7) + MUL(strength.popularity, 29);
    in = in * T(0xDFE6 + division - 1) * (uint8_t)(20 - c->bad_run);
    out = strength.wages * 20;
    if (out >= in)
        c->wants = SELLS;
    else if (c->bad_run < 2)
        c->wants = 0;
    else if (men_count(c) == SQUAD)
        c->wants = SELLS;
    for (i = 1; i <= SQUAD; ++i) {
        m = man_of(c, i);
        if (!m)
            continue;
        man_tires(m);
        if (team == ours || m->morale >> 1 >= divide(MUL(m->notoriety, 100), strength.notoriety + 1))
            continue;
        ++leavers;
        form_lost(team, m, i);
        if (!m->position)
            leavers += 20;
    }
    if (leavers >= 21)
        c->wants |= LEAVES;
}

void *clubs_think(void)
{
    uint8_t i;

    for (i = 0; i != SQUAD; ++i)
        club_thinks(division_list()[i]);
    if (week == 1)
        for (i = 0; i != SQUAD; ++i)
            money_add(club_of(division_list()[i]), money_get(season_money));
    return 0;
}

/* The day of a match: the transfers, the round, and what comes after it. */
void *league_day(void)
{
    cup_match = 0;
    clear(results, 128);
    market_week();
    scout_job = 0;
    clear(recent, 100);
    round_play();
    clubs_think();
    return 0;
}
