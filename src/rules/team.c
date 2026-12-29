/* What the player does with his men. */
#include "rules.h"

count_t count;

/* The most men in each position, every second byte. */
#define MOST_MEN 0xE053

void *team_count(void)
{
    uint8_t i;
    club_t *c = club_of(ours);
    man_t *m;

    clear((uint8_t *)&count, sizeof count);
    for (i = 1; (m = man_of(c, i)) != 0; ++i) {
        ++count.men;
        if (m->position) {
            ++count.in[m->position];
            ++count.all;
        }
    }
    return 0;
}

/* GK, DF, MF, AT or SB for a man. A man with a position loses it. Returns 0 when
 * there is no room. */
uint8_t position_change(uint8_t place, uint8_t position)
{
    man_t *m = man_of(club_of(ours), place);

    team_count();
    if (m->position)
        m->position = NONE;
    else if (count.in[position] != T(MOST_MEN + 2 * position))
        m->position = position;
    else
        return 0;
    team_count();
    return 1;
}

uint8_t unfit_man(void)
{
    uint8_t i;
    man_t *m;

    for (i = 1; (m = man_of(club_of(ours), i)) != 0; ++i)
        if (m->position && m->fitness < FIT)
            return i;
    return 0;
}

/* The sessions of the physio (0) or the trainer (1) that are free. */
uint8_t sessions_left(uint8_t kind)
{
    const uint8_t *p = kind ? training : treatment;
    uint8_t i, n = kind ? staff(TRAINERS, trainer)->sessions : staff(PHYSIOS, physio)->sessions;

    for (i = SQUAD; i; --i)
        if (*p++)
            --n;
    return n;
}

/* A man starts or stops. skill is 1 to 4 for training. */
uint8_t session_change(uint8_t kind, uint8_t place, uint8_t skill)
{
    uint8_t *p = (kind ? training : treatment) + (uint8_t)(place - 1);

    if (*p)
        *p = 0;
    else if (!sessions_left(kind))
        return 0;
    else
        *p = kind ? skill << 3 | staff(TRAINERS, trainer)->days : staff(PHYSIOS, physio)->days;
    return 1;
}
