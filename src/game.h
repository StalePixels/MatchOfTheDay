/* The program around the rules: the memory plan, and what the banks share. */
#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include <arch/zxn.h>
#include "mem/mem.h"
#include "spooge.h"
#include "rules/rules.h"

/* --- memory plan: 8K pages ------------------------------------------------- *
 *
 * 10, 11     the system variables of NextZXOS, for file calls
 * 18 to 23   Layer 2, the first buffer
 * 24, 25     the state: 0x5000 to 0x8FFF of the original, in MMU0 and MMU1
 * 26         its tables and texts: 0xCE00 to 0xEDFF, in MMU2
 * 27         the palettes: 512 bytes for each LOOK_, then the next one
 * 32 to 37   Layer 2, the second buffer
 * 38, 39     code: bank screens
 * 44 to 47   code: banks rules and ui
 * 48 to 53   the original's program, and
 * 54, 55     its match highlights, as gfx/pictures.json says
 * 56 to 60   the pictures
 * 61 to 64   the office, 256 x 128
 * 65 to 68   the studio, 256 x 128
 * 69 to 74   the pitch of the first half, 256 x 176
 * 75 to 80   the pitch of the second half
 *
 * MMU3 is a window. A function that maps it puts nothing back. MMU2 is another
 * page only inside the functions of gfx.c and files.c. */
#define BANK_RULES 22
#define BANK_UI    23
#define BANK_SCREENS 19
#define PAGE_SYSTEM 10
#define PAGE_L2_A   18
#define PAGE_L2_B   32
#define PAGE_STATE  24
#define PAGE_STATE_1 25
#define PAGE_TABLES 26
#define PAGE_COLOURS 27
#define PAGE_HIGH   54
#define PAGE_OFFICE 61
#define PAGE_STUDIO 65
#define PAGE_PITCH  69
#define PAGE_PITCH_2 75

#define SOURCE ((uint8_t *)0x4000)
#define WINDOW ((uint8_t *)0x6000)
#define window(page) ZXN_NEXTREGA(REG_MMU3, page)

#define FAR(f, bank) sp_far16((sp_far16_fn_t)(f), SP_BANK16(bank))
#define RULE(f)   FAR(f, BANK_RULES)
#define SCREEN(f) FAR(f, BANK_SCREENS)

/* Small tables that the original has between its code. files.c copies them to
 * the free part of the state's first page. */
#define BOXES     AT(0x5100)        /* x, y, width in characters, height */
#define MOUTHS    AT(0x5190)        /* 20 steps of a mouth that talks */
#define BLINKS    AT(0x51B0)        /* 30 steps of the eyes */
#define LINES     AT(0x51D0)        /* 14 steps of the computer's line */
#define SWINGS    AT(0x51E0)        /* 4 steps of the toy */

#define DAY_WEEK  AT(0x51F0)        /* a text: the day, and the word for week */

/* --- main.c ------------------------------------------------------------------ */

extern volatile uint8_t quiet;      /* 1: the interrupt only counts */
extern uint8_t steps;               /* fiftieths of a second since the last picture */
void frame(void);                   /* waits for the next picture */
void wait50(uint16_t n);            /* fiftieths of a second */
extern uint8_t restart;             /* 1: the manager has lost his job */

/* --- files.c: the only code that reads the card -------------------------------- */

void files_start(void);             /* once, with the ROM in place */
uint8_t game_save(void);            /* 0 when it is good */
uint8_t game_load(void);

/* --- input.c ---------------------------------------------------------------------- */

#define KEY_LEFT  1
#define KEY_RIGHT 2
#define KEY_UP    4
#define KEY_DOWN  8
#define KEY_FIRE  16

extern uint8_t controls;            /* 1 to 4, as the original has them */
extern uint8_t keys;                /* what is down now */
void keys_read(void);
uint8_t fire(void);                 /* 1 once for each press; keys_read() comes first */
uint8_t number_key(void);           /* 1 to 5, or 0 */

#define POINT_CROSS 0
#define POINT_FREE  6               /* 1 to 5 are the positions */
#define POINT_INFO  7
#define POINT_NONE  255
extern uint8_t point_x, point_y;    /* its top left corner */
extern uint8_t point_low;           /* the highest line that it can reach */
extern uint8_t point_shape;
void point_draw(void);
void point_hide(void);
uint8_t point_move(void);           /* one picture. 1: fire */

/* --- gfx.c ---------------------------------------------------------------------------- *
 *
 * A screen is drawn in the hidden buffer, and screen_show() brings it. After
 * that, drawing goes to the buffer that shows. */

#define LOOK_DESK   0
#define LOOK_OFFICE 1
#define LOOK_STUDIO 2
#define LOOK_PITCH  3

#define THEME_NAVY  0
#define THEME_BLACK 1
#define THEME_PAPER 2
#define THEME_GREEN 3
#define THEME_CYAN  4
#define THEME_RED   5

void screen_new(uint8_t look, uint8_t theme);   /* draws the background of a theme */
void screen_show(void);
void colour_next(uint8_t i, uint8_t r, uint8_t g, uint8_t b);   /* after screen_new() */
void band(uint8_t x, uint8_t y, uint16_t w, uint8_t h);     /* the background again */
void box(uint8_t x, uint8_t y, uint16_t w, uint8_t h, uint8_t colour);
void panel(uint8_t x, uint8_t y, uint16_t w, uint8_t h, uint8_t colour);    /* with an edge */
void button(uint8_t x, uint8_t y, uint8_t w);               /* the red one for EXIT */
void boxes(uint8_t first, uint8_t n);                       /* from BOXES */
void scene(uint8_t page, uint8_t pages);
void picture(uint16_t pic, uint16_t first, uint8_t rows, uint8_t x, uint8_t y);
uint8_t spare_page(void);                                   /* the first page of the hidden buffer */
uint8_t *row_at(uint8_t y);                                 /* maps the window */

#define BLACK   0
#define WHITE   1
#define SHADE   2
#define DARK    7
#define C_PAPER 120         /* of the theme: panel, edges, two colours for rows */
#define C_LIGHT 124
#define C_DEEP  125
#define C_ROW_1 126
#define C_ROW_2 127

/* Text: 8 colours, one for each row of a letter. */
#define TINT_WHITE  8
#define TINT_YELLOW 16
#define TINT_CYAN   24
#define TINT_GREEN  32
#define TINT_RED    40
#define TINT_DARK   48
#define TINT_GREY   56
#define TINT_MAGENTA 80
extern uint8_t px, py;              /* where the next letter goes */
extern uint8_t ink, shade;          /* the first of the 8; the shadow, 0 for none */
extern uint8_t text_down;           /* pixels that text() moves a text down */
void letter(uint8_t c);
void letters(const uint8_t *s, uint8_t n);
void text(const uint8_t *t);        /* a text of the original: its count first */
void text_at(uint8_t x, uint8_t y, const uint8_t *s, uint8_t n);
void number(uint32_t v);            /* right in a field of 8 letters from px */
void number_at(uint8_t x, uint8_t y, uint32_t v);
void name_print(man_t *m);          /* a man, and the next line */
void face(const uint8_t *f, uint8_t x, uint8_t y);
void man_face(uint8_t *f, uint16_t n);

/* sprites: slot 0 is the pointer */
void sprites_off(void);
void sprite(uint8_t which, uint16_t x, uint8_t y, uint8_t flags, uint8_t pattern);
void pattern(uint8_t n, uint16_t pic, uint16_t first, uint8_t skip, uint8_t rows);

/* --- bank ui ---------------------------------------------------------------------------- */

void *ui_start(void);               /* controls, and the team */
void *ui_desk(void);                /* until the career ends */

/* --- bank screens ------------------------------------------------------------------------- */

void *see_selection(void);
void *see_cash(void);
void *see_table(void);
void *see_fixtures(void);
void *see_matches(void);
void *see_results(void);
void *see_season(void);
void *see_report(void);             /* what the scout has found */
void *see_schedule(void);           /* sees: 0 the physio, 1 the trainer */
void *see_men(void);                /* sees: 0 unfit, 1 injured, 2 lost form */
void *see_highlights(void);
extern uint8_t sees;

/* --- shared.c --- */

extern uint8_t at_desk, waits_fire; /* what the program waits for. The tests read them */
void fire_wait(void);               /* the screen comes with "press fire", and waits for it */
void exit_draw(uint8_t x);          /* EXIT, at the bottom */
void man_panel(uint16_t n);         /* the labels, and all about a man */
void skill_bars(man_t *m, uint8_t x, uint8_t y);
extern const uint8_t *const position_names;     /* 2 letters each, from 0 */

#endif
