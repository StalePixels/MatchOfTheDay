/* The strength of a team, and how a club of the computer trains and chooses it. */
#include "rules.h"

uint8_t losing_form;

/* What a skill is worth at a fitness. */
uint8_t share(uint8_t value, uint8_t fitness)
{
    return (uint8_t)((uint16_t)value * (uint8_t)(fitness - FIT) / 20);
}

void form_lost(uint8_t team, man_t *m, uint8_t place)
{
    uint8_t i;

    if (week < 9)
        return;
    i = r10() & 3;
    if (m->now[i])
        --m->now[i];
    if (team == ours)
        recent[(uint8_t)(place - 1)] |= 2;
}

void strength_make(uint8_t team)
{
    club_t *c = club_of(team);
    man_t *m;
    uint8_t i, k, top, p;
    uint16_t sum, now;

    for (i = 0; i != 5; ++i)
        strength.line[i] = 0;
    strength.notoriety = strength.popularity = strength.morale = 0;
    strength.wages = 0;

    for (i = 1; i <= SQUAD; ++i) {
        m = man_of(c, i);
        if (!m)
            continue;
        p = m->position;
        if (p) {
            strength.notoriety += m->notoriety;
            strength.popularity += m->popularity;
        }
        if (p && p != SB) {
            top = 0;
            for (k = 0; k != 4; ++k)
                if (m->best[k] > top)
                    top = m->best[k];
            strength.line[p] += (uint16_t)m->now[(uint8_t)(p - 1)] * (uint8_t)(m->fitness - FIT) / 20;
            sum = divide(MUL(m->best[(uint8_t)(p - 1)], 100), top);
            m->morale = (uint8_t)sum;
            strength.morale += sum;
        } else {
            sum = now = 0;
            for (k = 0; k != 4; ++k) {
                sum += m->best[k];
                now += m->now[k];
            }
            m->morale = (uint8_t)divide(MUL(now, 80), sum);
            if (losing_form)
                form_lost(team, m, i);
        }
        strength.wages += m->wage;
    }
    strength.morale /= 11;
    for (i = GK; i != SB; ++i)
        strength.line[i] = MUL(strength.line[i], strength.morale) / 100;
}

void *our_strength(void)
{
    uint8_t i;

    strength_make(ours);
    for (i = 0; i != 5; ++i)
        our_line[i] = strength.line[i];
    return 0;
}

/* --- the choice of a team --- */

#define value squad_values              /* AT, MF, DF, GK */

void team_choose(club_t *c)
{
    man_t *m;
    uint8_t i, k, n, top, who, fit = 0;

    for (i = 0; i != SQUAD; ++i) {
        for (k = 0; k != 4; ++k)
            value[i][k] = 0;
        m = man_of(c, i + 1);
        if (!m)
            continue;
        if (m->fitness > FIT) {
            for (k = 0; k != 4; ++k)
                value[i][k] = share(m->now[(uint8_t)(3 - k)], m->fitness);
            ++fit;
        }
        m->position = NONE;
    }
    if (fit > 13)
        fit = 13;
    for (n = 1; n <= fit; ++n) {
        k = n < 12 ? ATT - T(0xDF99 + n) : n - 11;
        top = 1;
        who = 0;
        for (i = 0; i != SQUAD; ++i)
            if (value[i][k] >= top) {
                top = value[i][k];
                who = i + 1;
            }
        if (!who)
            continue;
        man_of(c, who)->position = T(0xDF99 + n);
        for (k = 0; k != 4; ++k)
            value[(uint8_t)(who - 1)][k] = 0;
    }
}

/* --- the staff of a club of the computer --- */

typedef struct PACKED {
    uint8_t sessions, points;
    uint16_t cost;
} budget_t;

static uint8_t care, lessons;           /* what is left of both */
static budget_t *carer, *teacher;

static void man_care(man_t *m)
{
    uint8_t n = least(100 - m->fitness, carer->points, care);

    m->fitness += n;
    care -= n;
}

static void man_teach(man_t *m)
{
    uint8_t n, k = m->position;

    k = !k || k == SB ? r10() & 3 : k - 1;
    n = m->best[k] - m->now[k];
    if (!n)
        return;
    n = least(n, teacher->points, lessons);
    m->now[k] += n;
    lessons -= n;
}

void club_prepare(uint8_t team)
{
    club_t *c = club_of(team);
    man_t *m;
    uint8_t i, turn, known, d = division - 1;
    uint8_t split = T(0xDFDA + d);

    carer = (budget_t *)TABLE(0xE002) + d;
    teacher = (budget_t *)TABLE(0xE012) + d;
    care = carer->sessions;
    lessons = teacher->sessions;
    for (turn = 0; turn != 2; ++turn)
        for (i = 1; i <= SQUAD; ++i) {
            m = man_of(c, i);
            if (!m)
                continue;
            if (care && (m->position != NONE) != turn && m->fitness != 100)
                man_care(m);
            known = m->popularity >= split;
            if (lessons && known != turn)
                man_teach(m);
        }
}

void *our_choice(void)
{
    team_choose(club_of(ours));
    return 0;
}
