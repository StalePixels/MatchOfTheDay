/* Numbers, and where things are. */
#include "rules.h"

/* What the rules share with the screens. */
uint8_t pair[2];                /* the teams of a match: home, away */
uint8_t cup_ours;               /* 1: the player's team was in this cup round */
uint8_t market_place, market_paid;
uint16_t market_price;
uint16_t our_line[5];
strength_t strength;
uint8_t squad_values[SQUAD][4];
uint8_t match_plan[12];
side_t side[2];

uint16_t chance(void)
{
    uint8_t *s = AT(0x88ED);
    uint16_t low = M16(0x88ED), high = M16(0x88EF), add, more;
    uint8_t top = s[1], n;

    n = top << 1;                       /* both parts have these 7 bits */
    more = (uint16_t)s[2] << 9 | n;
    if (top & 0x80)
        more += 0x101;
    if (s[3] & 0x40)
        ++n;
    add = (uint16_t)n << 8 | (uint8_t)(high >> 6);
    low += add;
    high += more;
    if (low < add)
        ++high;
    if (!(high & 0x8000)) {
        ++low;
        if (!low)
            ++high;
    }
    high &= 0x7FFF;
    M16(0x88ED) = low;
    M16(0x88EF) = high;
    return low;
}

uint8_t r10(void)
{
    uint8_t n;

    do
        n = (uint8_t)chance() & 15;
    while (n > 10);
    return n;
}

uint8_t r100(void)
{
    uint8_t n;

    do
        n = (uint8_t)chance() & 127;
    while (n > 100);
    return n;
}

uint8_t r20(void)
{
    uint8_t n;

    do {
        n = r10();
        n += r10();
    } while (!n);
    return n;
}

uint8_t r12(void)
{
    uint8_t n = r10() + 1;

    return n + (r10() & 1);
}

uint16_t divide(uint16_t a, uint16_t b)
{
    return b ? a / b : a;
}

uint8_t least(uint8_t a, uint8_t b, uint8_t c)
{
    if (b < a)
        a = b;
    return c < a ? c : a;
}

uint32_t money_get(const uint8_t *p)
{
    return (uint32_t)p[2] << 16 | (uint16_t)(p[1] << 8 | p[0]);
}

void money_put(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
}

void money_add(club_t *c, uint32_t v)
{
    v += money_get(c->money);
    if (v & 0x800000)
        v = 0x7FFFFF;
    money_put(c->money, v);
}

uint8_t money_take(club_t *c, uint32_t v)
{
    uint8_t less;

    v = money_get(c->money) - v;
    less = (v & 0x800000) != 0;
    money_put(c->money, less ? 0 : v);
    return less;
}

char *team_name(uint8_t team)
{
    return (char *)AT(0x7ED4) + (uint16_t)(team - 1) * 17;
}

club_t *club_of(uint8_t team)
{
    uint8_t record = team_name(team)[16];

    return (club_t *)AT(0x8424) + (uint8_t)(record - 1);
}

man_t *man(uint16_t n)
{
    return (man_t *)AT(0x5FB4) + (n - 1);
}

man_t *man_of(club_t *c, uint8_t place)
{
    uint16_t n;

    if (place > SQUAD)
        return 0;
    n = c->men[(uint8_t)(place - 1)];
    return n ? man(n) : 0;
}

uint8_t *division_list(void)
{
    return AT(0x8870) + (uint8_t)((division - 1) * 20);
}

uint8_t team_of_record(uint8_t record)
{
    uint8_t n = 1;
    const char *p = team_name(1) + 16;

    while ((uint8_t)*p != record) {
        p += 17;
        ++n;
    }
    return n;
}

staff_t *staff(uint16_t list, uint8_t n)
{
    return (staff_t *)TABLE(list) + (uint8_t)(n - 1);
}

uint8_t men_count(club_t *c)
{
    uint8_t n = 0;

    while (n != SQUAD && c->men[n])
        ++n;
    return n;
}

void clear(uint8_t *p, uint8_t n)
{
    do
        *p++ = 0;
    while (--n);
}

/* Match n, from 1, of the round that comes. */
void round_pair(uint8_t n)
{
    uint8_t r = round_no + 1, i = 2 * (n - 1), k = r >> 1;
    const uint8_t *t;

    if (r & 1) {
        k += 4;
        if (k >= 20)
            k -= 19;
    }
    t = TABLE(0xDC2B) + 20 * (uint16_t)(k - 1) + i;
    pair[r & 1] = team_of_record(t[0]);
    pair[!(r & 1)] = team_of_record(t[1]);
}
