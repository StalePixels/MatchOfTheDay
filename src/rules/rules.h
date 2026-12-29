/* The rules of the game. They change the state and never draw.
 *
 * The state is the player's file, in memory as the original has it: men, teams,
 * clubs, and the variables that docs/map.md lists. M(address) is a byte of it,
 * T(address) a byte of the tables and texts. There is no hardware here, and with
 * HOST it compiles for the computer too, where test/rules compares it with the
 * original.
 *
 * A comment that starts with "Fault" marks a mistake of the original. */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>

#ifdef HOST
extern uint8_t mem[65536];
#define AT(a) (mem + (a))
#define SCOUT_WEIGHTS (mem + 0x9ACC)
#define TABLE(a) (mem + (a))
#define PACKED __attribute__((packed))
#else
/* game.h has the pages: 0x5000 to 0x8FFF is in MMU0 and MMU1, 0xCE00 to 0xEDFF
 * in MMU2. */
#define AT(a) ((uint8_t *)((a) - 0x5000))
#define SCOUT_WEIGHTS AT(0x51E7)        /* AT, MF, DF, GK from the second on; files.c copies them */
#define TABLE(a) ((uint8_t *)((a) - 0x8E00))
#define PACKED
#endif

#define M(a) (*AT(a))
#define T(a) (*TABLE(a))
/* The low 16 bits of a product, as in the original. */
#define MUL(a, b) ((uint16_t)((uint16_t)(a) * (uint16_t)(b)))
#define M16(a) (*(uint16_t *)AT(a))

enum { NONE, GK, DF, MF, ATT, SB };

#define MEN 332
#define SQUAD 20
#define FIT 80                  /* a man below this cannot play */

typedef struct PACKED {
    char name[8];
    uint8_t morale, notoriety, popularity, fitness;
    uint8_t position;
    uint8_t best[4], now[4];    /* GK, DF, MF, AT */
    uint16_t wage;
    uint8_t taken;
} man_t;

typedef struct PACKED {
    uint16_t men[SQUAD];
    uint8_t won, drawn, lost, goals, against, points;
    uint8_t money[3];
    uint16_t capacity, gate;
    uint8_t bad_run, wants;
} club_t;

#define SELLS  8
#define LEAVES 16

typedef struct PACKED {
    char name[11];
    uint8_t face[5];
    uint16_t wage;
    uint8_t sessions, days;     /* days, or points for the club of a computer */
} staff_t;

/* The state by name. */
#define events      AT(0x88C0)
#define home_team   M(0x88DE)
#define away_team   M(0x88DF)
#define scenes      AT(0x88E0)
#define our_side    M(0x88EC)
#define cup_match   M(0x88F1)
#define cup_round   M(0x88F2)
#define shown_man   M16(0x88FF)
#define desk_day    M(0x8902)
#define desk_weekday M(0x8903)
#define desk_week   M(0x8904)
#define weekday     M(0x8905)
#define week        M(0x8906)
#define slot        M(0x8907)
#define ours        M(0x8908)
#define division    M(0x8909)
#define round_no    M(0x890A)
#define physio      M(0x890B)
#define trainer     M(0x890C)
#define scout       M(0x890D)
#define scout_job   M(0x890E)
#define highlights  M(0x8915)
#define treatment   AT(0x8916)
#define training    AT(0x892A)
#define for_sale    AT(0x893E)
#define recent      AT(0x8952)
#define free_men    AT(0x8966)
#define signings    AT(0x898E)
#define wanted_position M(0x89B6)
#define wanted_skill M(0x89B7)
#define report_ours AT(0x89B8)
#define report_next AT(0x89BE)
#define scout_away  M(0x89C4)
#define looked_at   M16(0x89CA)
#define asked       M(0x89CC)
#define asked_man   M16(0x89CD)
#define asked_by    M(0x89CF)
#define news        M(0x89D0)
#define offer       M(0x89D1)
#define offer_team  M(0x89D2)
#define results     AT(0x89D6)
#define cup_teams   AT(0x8A56)
#define cup_week    M(0x8A96)
#define cup_winner  M(0x8A98)
#define moves       M(0x8A9A)
#define moved       AT(0x8A9B)
#define our_gate    M16(0x8AB4)
#define season_money AT(0x8AB6)

#define FIXED 0x80
#define EVENT_MATCH 12
#define EVENT_NEWS  13
#define EVENT_OFFER 3
#define EVENT_SCOUT 5
#define NO_TRANSFERS 29         /* from this week on */

/* --- core.c, in main memory --- *
 *
 * WORKAROUND(z88dk bank-array-integer-range): the plain form of strength,
 * squad_values, match_plan and side is a static variable of the file that uses it. In a
 * bank they make z80asm warn. */
uint16_t chance(void);
uint8_t r10(void);
uint8_t r100(void);
uint8_t r20(void);
uint8_t r12(void);
uint16_t divide(uint16_t a, uint16_t b);
uint8_t least(uint8_t a, uint8_t b, uint8_t c);
uint32_t money_get(const uint8_t *p);
void money_put(uint8_t *p, uint32_t v);
void money_add(club_t *c, uint32_t v);
uint8_t money_take(club_t *c, uint32_t v);      /* 1: there was not enough, and it is 0 */
club_t *club_of(uint8_t team);
char *team_name(uint8_t team);
man_t *man(uint16_t n);
man_t *man_of(club_t *c, uint8_t place);        /* place from 1; 0 when it is empty */
uint8_t *division_list(void);
uint8_t team_of_record(uint8_t record);
staff_t *staff(uint16_t list, uint8_t n);
uint8_t men_count(club_t *c);
void clear(uint8_t *p, uint8_t n);

#define PHYSIOS  0xDE1E
#define TRAINERS 0xDEA0
#define SCOUTS   0xDF22

/* --- squad.c --- */
typedef struct {
    uint16_t line[5];           /* by position; 0 is not used */
    uint16_t notoriety, popularity, morale;
    uint32_t wages;
} strength_t;

extern strength_t strength;
extern uint8_t squad_values[SQUAD][4];
void *our_strength(void);       /* fills our_line */
extern uint16_t our_line[5];    /* in main memory */
extern uint8_t losing_form;     /* 1 while a round is played */
void strength_make(uint8_t team);
void form_lost(uint8_t team, man_t *m, uint8_t place);
void team_choose(club_t *c);
void *our_choice(void);         /* the same for the player's team */
void club_prepare(uint8_t team);
uint8_t share(uint8_t value, uint8_t fitness);

/* --- season.c --- */
void *game_new(void);           /* clubs and men for the first start */
void *season_end(void);         /* the changes after the report */
void *career_reset(void);
extern int8_t moved_up;

/* --- market.c --- */
void *market_week(void);
void market_ask(uint8_t team);  /* a club asks for one of the player's men */
void market_look(uint8_t team); /* then it looks at the other clubs */
void move_man(uint8_t from, uint8_t to, uint8_t place);
void our_man_leaves(uint8_t place);
void *scout_reports(void);
extern uint8_t market_place, market_paid;
extern uint16_t market_price;
void *market_buy(void);         /* from a list of the scout; market_place in it */
void *market_sell(void);

extern uint8_t wanted_limit;

/* --- match.c --- */
/* One side of a match. */
typedef struct {
    uint8_t team, goals;
    club_t *club;
    uint16_t line[5];
} side_t;

extern side_t side[2];
extern uint8_t match_plan[12];  /* who does what in each scene */
extern uint8_t pair[2];
void round_pair(uint8_t n);
void *round_play(void);
void *cup_play(void);
extern uint8_t cup_ours;

/* --- week.c --- */
void *slot_done(void);          /* 1: a new day. 2: the season is over */
void *scout_send(void);
uint8_t next_opponent(void);
void *job_take(void);
void *clubs_think(void);
void *league_day(void);

/* --- team.c, in main memory: what the player does with his men --- */
typedef struct {
    uint8_t in[6];              /* men in each position */
    uint8_t all, men;
} count_t;
extern count_t count;
void *team_count(void);
uint8_t position_change(uint8_t place, uint8_t position);
uint8_t unfit_man(void);        /* a man in the team who is not fit, or 0 */
uint8_t sessions_left(uint8_t kind);
uint8_t session_change(uint8_t kind, uint8_t place, uint8_t skill);

#endif
