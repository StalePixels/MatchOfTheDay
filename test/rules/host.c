/* What the rules need on the computer. */
#include "rules.h"

uint8_t mem[65536];

void choose_ours(void)
{
    team_choose(club_of(ours));
}

void choose_team(uint8_t team)
{
    team_choose(club_of(team));
}
