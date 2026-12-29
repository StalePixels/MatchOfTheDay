/* Drawing on Layer 2, and the sprites. In main memory: the copies use MMU2 and
 * MMU3. MMU2 has the tables again when a function returns. */
#include <string.h>
#include <arch/zxn.h>
#include <z80.h>

#include "dma/dma.h"
#include "game.h"

uint8_t px, py, ink = TINT_WHITE, shade, text_down;

uint8_t screens_shown;                  /* counts them; the tests wait for it */

static uint8_t to_page = PAGE_L2_B;     /* the buffer that is drawn in */
static uint8_t shown = PAGE_L2_A;
static uint8_t theme;

#define source(page) ZXN_NEXTREGA(REG_MMU2, page)
#define tables_back() ZXN_NEXTREG(REG_MMU2, PAGE_TABLES)

uint8_t *row_at(uint8_t y)
{
    window(to_page + (y >> 5));
    return WINDOW + ((uint16_t)(y & 31) << 8);
}

uint8_t spare_page(void)
{
    return shown == PAGE_L2_A ? PAGE_L2_B : PAGE_L2_A;
}

/* --- areas ------------------------------------------------------------------------ */

static void run_fill(uint8_t *p, uint16_t w, uint8_t c)
{
    *p = c;
    if (--w)
        memcpy(p + 1, p, w);
}

void box(uint8_t x, uint8_t y, uint16_t w, uint8_t h, uint8_t colour)
{
    for (; h; --h, ++y)
        run_fill(row_at(y) + x, w, colour);
}

/* The background of a theme has 24 colours, from 96 on, for 8 lines each. */
void band(uint8_t x, uint8_t y, uint16_t w, uint8_t h)
{
    for (; h; --h, ++y)
        run_fill(row_at(y) + x, w, 96 + (y >> 3));
}

static void edges(uint8_t x, uint8_t y, uint16_t w, uint8_t h, uint8_t light, uint8_t deep)
{
    box(x, y, w, 1, light);
    box(x, y, 1, h, light);
    box(x, y + h - 1, w, 1, deep);
    box((uint8_t)(x + w - 1), y, 1, h, deep);
}

void panel(uint8_t x, uint8_t y, uint16_t w, uint8_t h, uint8_t colour)
{
    box(x, y, w, h, colour);
    edges(x, y, w, h, C_LIGHT, C_DEEP);
}

#define RED_1 3
#define RED_2 4
#define RED_3 5

void button(uint8_t x, uint8_t y, uint8_t w)
{
    uint8_t h = y > 181 ? 192 - y : 11;     /* the last one ends with the screen */

    box(x, y, w, h, RED_2);
    edges(x, y, w, h, RED_1, RED_3);
}

void boxes(uint8_t first, uint8_t n)
{
    const uint8_t *b = BOXES + 4 * first;

    for (; n; --n, b += 4)
        panel(b[0], b[1], (uint16_t)b[2] * 8, b[3], C_PAPER + (b[3] < 40));
}

/* --- pictures ---------------------------------------------------------------------- */

/* One row; a pixel with the index 227 stays out. */
static void row_over(uint8_t *to, const uint8_t *from, uint16_t w) __naked __z88dk_callee __preserves_regs(iyl,iyh)
{
    (void)to;
    (void)from;
    (void)w;
__asm
    pop af
    pop de
    pop hl
    pop bc
    push af
    ld a,0xE3
    ldirx
    ret
__endasm;
}
/* The same in C:
static void row_over(uint8_t *to, const uint8_t *from, uint16_t w)
{
    for (; w; --w, ++to, ++from)
        if (*from != 0xE3)
            *to = *from;
}
 */

static pic_t pic;

/* Rows of a picture, from row `first` of it. */
void picture(uint16_t n, uint16_t first, uint8_t rows, uint8_t x, uint8_t y)
{
    const uint8_t *from;

    pic_get(n, &pic);
    source(pic.page);
    from = SOURCE + pic.off + first * pic.w;
    for (; rows; --rows, ++y, from += pic.w)
        row_over(row_at(y) + x, from, pic.w);
    tables_back();
}

void scene(uint8_t page, uint8_t pages)
{
    uint8_t i;

    for (i = 0; i != pages; ++i) {
        source(page + i);
        window(to_page + i);
        sp_dma_copy(SOURCE, WINDOW, 8192);
    }
    tables_back();
}

/* --- text ---------------------------------------------------------------------------- */

#define FONT 0x8D01

/* Rows of a letter: a set bit gets the colour of its row. */
static void letter_rows(uint8_t *to, const uint8_t *from, const uint8_t *colours, uint16_t rows)
    __naked __z88dk_callee __preserves_regs(iyl,iyh)
{
    (void)to;
    (void)from;
    (void)colours;
    (void)rows;
__asm
    pop af
    pop hl
    pop de
    pop bc
    ex (sp),hl
    push af
    ld a,l
    pop hl
    ex (sp),hl
    ; hl to, de from, bc colours, a rows, and the return address on the stack
letter_row:
    push af
    ld a,(bc)
    inc bc
    push bc
    ld c,a
    ld a,(de)
    inc de
    ld b,8
letter_bit:
    rlca
    jr nc,letter_clear
    ld (hl),c
letter_clear:
    inc l
    djnz letter_bit
    ld a,l
    sub 8
    ld l,a
    inc h
    pop bc
    pop af
    dec a
    jr nz,letter_row
    ret
__endasm;
}
/* The same in C:
static void letter_rows(uint8_t *to, const uint8_t *from, const uint8_t *colours, uint16_t rows)
{
    uint8_t i, bits;

    for (; rows; --rows, to += 256, ++colours) {
        bits = *from++;
        for (i = 0; i != 8; ++i, bits <<= 1)
            if (bits & 128)
                to[i] = *colours;
    }
}
 */

static void letter_draw(uint8_t x, uint8_t y, const uint8_t *from, const uint8_t *colours)
{
    uint8_t n = 32 - (y & 31);

    if (n >= 8) {
        letter_rows(row_at(y) + x, from, colours, 8);
        return;
    }
    letter_rows(row_at(y) + x, from, colours, n);
    letter_rows(row_at(y + n) + x, from + n, colours + n, 8 - n);
}

static uint8_t row_colours[8], shade_colours[8], ink_set = 255, shade_set = 255;

void letter(uint8_t c)
{
    const uint8_t *from = AT(FONT) + (uint16_t)c * 8;
    uint8_t i;

    if (ink != ink_set) {
        ink_set = ink;
        for (i = 0; i != 8; ++i)
            row_colours[i] = ink + i;
    }
    if (c != ' ') {
        if (shade && px < 250) {            /* its last pixel would come at the left edge */
            if (shade != shade_set) {
                shade_set = shade;
                memset(shade_colours, shade, 8);
            }
            letter_draw(px + 1, py + 1, from, shade_colours);
        }
        letter_draw(px, py, from, row_colours);
    }
    px += 6;
}

void letters(const uint8_t *s, uint8_t n)
{
    for (; n; --n)
        letter(*s++);
}

void text_at(uint8_t x, uint8_t y, const uint8_t *s, uint8_t n)
{
    px = x;
    py = y;
    letters(s, n);
}

void text(const uint8_t *t)
{
    uint8_t n = *t++;

    do {
        while (!*t) {
            px = t[1];
            py = t[2] + text_down;
            t += 3;
        }
        if (*t == 255)
            return;
        letter(*t++);
    } while (--n);
}

void number(uint32_t v)
{
    uint8_t x = px, i = 8;

    px += 48;
    do {
        px -= 6;
        letter('0' + (uint8_t)(v % 10));
        px -= 6;
        v /= 10;
        --i;
    } while (v && i);
    px = x + 48;
}

void number_at(uint8_t x, uint8_t y, uint32_t v)
{
    px = x;
    py = y;
    number(v);
}

void name_print(man_t *m)
{
    uint8_t x = px;

    letter(m->name[0]);
    letter('.');
    px += 2;
    letters((const uint8_t *)m->name + 1, 7);
    px = x;
    py += 8;
}

/* --- faces ----------------------------------------------------------------------------- */

void face(const uint8_t *f, uint8_t x, uint8_t y)
{
    static uint8_t p[5];

    memcpy(p, f, 5);
    picture(PIC_FACE_HAIR, 17 * p[0], 17, x, y);
    picture(PIC_FACE_EYES, 7 * p[1], 7, x, y + 17);
    picture(PIC_FACE_CHIN, 16 * p[2], 16, x, y + 24);
    picture(PIC_FACE_NOSE, 4 * p[3], 4, x + 16, y + 23);
    picture(PIC_FACE_MOUTH, 3 * p[4], 3, x + 16, y + 30);
}

void man_face(uint8_t *f, uint16_t n)
{
    f[0] = n & 3;
    f[1] = (n >> 2) & 1;
    f[2] = (n >> 3) & 3;
    f[3] = (n >> 5) & 3;
    f[4] = (n >> 7) & 1;
}

/* --- colours ------------------------------------------------------------------------------ *
 *
 * A page has the 256 colours of each look, 2 bytes each: RRRGGGBB, then the
 * lowest bit of blue. NOW is what shows, NEXT what the hidden buffer needs. */

#define NOW  0x1000
#define NEXT 0x1200

/* Of each theme: the first and the last colour of the background, the panels, the
 * edges and the rows, as red, green and blue from 0 to 7. */
static const uint8_t themes[6][8][3] = {
    { {0,2,5}, {0,0,1}, {0,1,3}, {0,2,5}, {3,4,7}, {0,0,1}, {0,1,4}, {0,1,3} },     /* navy */
    { {0,1,3}, {0,0,0}, {0,0,1}, {1,1,3}, {3,3,5}, {0,0,0}, {1,1,2}, {0,0,1} },     /* black */
    { {7,7,6}, {7,7,4}, {7,7,6}, {6,6,5}, {7,7,7}, {4,3,2}, {7,7,6}, {6,6,5} },     /* paper */
    { {1,5,2}, {0,2,0}, {0,3,1}, {1,5,1}, {2,6,2}, {0,1,0}, {0,4,1}, {0,3,1} },     /* green */
    { {1,6,7}, {0,2,4}, {0,4,5}, {0,3,5}, {3,7,7}, {0,1,3}, {0,4,5}, {0,3,5} },     /* cyan */
    { {0,2,5}, {0,0,1}, {4,0,0}, {5,1,0}, {7,3,2}, {2,0,0}, {4,0,0}, {5,1,0} },     /* red panels on navy */
};

static void colour_put(uint8_t *p, uint8_t r, uint8_t g, uint8_t b)
{
    p[0] = r << 5 | g << 2 | b >> 1;
    p[1] = b & 1;
}

/* One colour of the hidden buffer. */
void colour_next(uint8_t i, uint8_t r, uint8_t g, uint8_t b)
{
    window(PAGE_COLOURS);
    colour_put(WINDOW + NEXT + 2 * (uint16_t)i, r, g, b);
}

/* `phase` of 3 moves the steps of red, green and blue apart, so that there are more of
 * them. */
static uint8_t mixed(uint8_t a, uint8_t b, uint8_t i, uint8_t phase)
{
    return (a * (uint8_t)(23 - i) + b * i + 4 + 7 * phase) / 23;
}

static void theme_colours(void)
{
    const uint8_t (*t)[3] = themes[theme];
    uint8_t i, *p = WINDOW + NEXT + 2 * 96;

    for (i = 0; i != 24; ++i, p += 2)
        colour_put(p, mixed(t[0][0], t[1][0], i, 0), mixed(t[0][1], t[1][1], i, 1), mixed(t[0][2], t[1][2], i, 2));
    p = WINDOW + NEXT + 2 * C_PAPER;
    for (i = 2; i != 8; ++i) {
        colour_put(p, t[i][0], t[i][1], t[i][2]);
        p += i == 3 ? 6 : 2;
    }
}

/* All colours at n eighths. */
static void colours_out(uint8_t n)
{
    static uint8_t level[8];
    const uint8_t *p = WINDOW + NOW;
    uint8_t i, v, b;

    for (i = 0; i != 8; ++i)
        level[i] = (i * n + 4) >> 3;
    window(PAGE_COLOURS);
    ZXN_NEXTREG(REG_PALETTE_CONTROL, 0x10);         /* Layer 2, the first; all first ones show */
    ZXN_NEXTREG(REG_PALETTE_INDEX, 0);
    i = 0;
    do {
        v = p[0];
        b = level[(uint8_t)((v & 3) << 1 | p[1])];
        v = level[v >> 5] << 5 | level[(v >> 2) & 7] << 2 | b >> 1;
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, v);
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, b & 1);
        p += 2;
    } while (++i);
}

void screen_new(uint8_t look, uint8_t t)
{
    to_page = spare_page();
    theme = t;
    window(PAGE_COLOURS);
    memcpy(WINDOW + NEXT, WINDOW + 512 * look, 512);
    if (look == LOOK_DESK)
        theme_colours();
    ink = TINT_WHITE;
    shade = SHADE;
    band(0, 0, 256, 192);
}

void screen_show(void)
{
    uint8_t n;

    sprites_off();
    for (n = 7; n != 255; --n) {
        frame();
        colours_out(n);
    }
    ZXN_NEXTREGA(REG_LAYER_2_RAM_BANK, to_page >> 1);
    shown = to_page;
    ++screens_shown;
    memcpy(WINDOW + NOW, WINDOW + NEXT, 512);
    for (n = 1; n != 9; ++n) {
        frame();
        colours_out(n);
    }
}

/* --- sprites ------------------------------------------------------------------------------- */

void sprites_off(void)
{
    uint8_t i;

    for (i = 0; i != 64; ++i)
        sprite(i, 0, 0, 1, 0);
}

/* x and y are places on Layer 2. flags bit 0: it does not show. The others are
 * those of the hardware's third byte. */
void sprite(uint8_t which, uint16_t x, uint8_t y, uint8_t flags, uint8_t n)
{
    static uint8_t a[4];

    x += 32;
    a[0] = (uint8_t)x;
    a[1] = y + 32;
    a[2] = (flags & 0xFE) | (x >> 8);
    a[3] = flags & 1 ? 0 : 0x80 | n;
    IO_SPRITE_SLOT = which;
    z80_otir(a, 0x57, 4);
}

/* A pattern of 16 x 16 from rows of a picture. The rest is transparent. `skip`
 * pixels at the left of the picture stay out. */
void pattern(uint8_t n, uint16_t p, uint16_t first, uint8_t skip, uint8_t rows)
{
    static uint8_t line[16];
    uint8_t i;
    const uint8_t *from;

    pic_get(p, &pic);
    from = SOURCE + pic.off + first * pic.w + skip;
    IO_SPRITE_SLOT = n;
    for (i = 0; i != 16; ++i, from += pic.w) {
        if (i < rows) {
            source(pic.page);
            memcpy(line, from, 16);
            tables_back();
        } else
            memset(line, 0xE3, 16);
        z80_otir(line, 0x5B, 16);
    }
}
