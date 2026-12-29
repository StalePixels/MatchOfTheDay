/* The files on the card: the original, our own pictures at the end of the NEX,
 * and the saved game.
 *
 * A file call needs the ROM in MMU0 and MMU1 and the system variables in MMU2.
 * In play the state is there. */
#include <errno.h>
#include <string.h>
#include <arch/zxn.h>
#include <arch/zxn/esxdos.h>
#include <z80.h>

#include "file/file.h"
#include "game.h"

static void rom_in(void)
{
    quiet = 1;
    ZXN_NEXTREG(REG_MMU0, 255);
    ZXN_NEXTREG(REG_MMU1, 255);
    ZXN_NEXTREG(REG_MMU2, PAGE_SYSTEM);
}

static void rom_out(void)
{
    ZXN_NEXTREG(REG_MMU0, PAGE_STATE);
    ZXN_NEXTREG(REG_MMU1, PAGE_STATE_1);
    ZXN_NEXTREG(REG_MMU2, PAGE_TABLES);
    quiet = 0;
}

/* --- our own masks ------------------------------------------------------------------ *
 *
 * tools/scenes.py makes them: a byte for each pixel of the office, the studio and
 * the pitch in both halves, to XOR over the pixels of the original. They end where
 * SPO/OGE's data starts. */

#define SCENES_SIZE 155648L

static void scenes_read(void)
{
    uint8_t page = PAGE_OFFICE;
    uint16_t n;
    int32_t at = SCENES_SIZE;

    if (sp_nex_data_seek(-at))
        return;
    for (; page <= PAGE_PITCH_2 + 5; ++page) {
        n = page == PAGE_PITCH + 5 || page == PAGE_PITCH_2 + 5 ? 4096 : 8192;
        window(page);
        sp_nex_data_read(WINDOW, n);
    }
}

/* --- the parts of the original ---------------------------------------------------------- */

#define MAIN_PAGE 48
#define MAIN_FIRST 0x5FB4
#define HIGH_FIRST 0xC000

/* Bytes of the original's program to a page. Both can run on into the next one. */
static void part_copy(uint8_t from_page, uint16_t offset, uint8_t to_page, uint16_t to, uint16_t n)
{
    static uint8_t block[256];
    uint16_t k;

    from_page += offset >> 13;
    offset &= 0x1FFF;
    to_page += to >> 13;
    to &= 0x1FFF;
    while (n) {
        k = n > 256 ? 256 : n;
        if (k > 0x2000 - offset)
            k = 0x2000 - offset;
        if (k > 0x2000 - to)
            k = 0x2000 - to;
        window(from_page);
        memcpy(block, WINDOW + offset, k);
        window(to_page);
        memcpy(WINDOW + to, block, k);
        n -= k;
        offset += k;
        if (offset == 0x2000) {
            offset = 0;
            ++from_page;
        }
        to += k;
        if (to == 0x2000) {
            to = 0;
            ++to_page;
        }
    }
}

#define MAIN(a) MAIN_PAGE, (uint16_t)((a) - MAIN_FIRST)
#define STATE(a) PAGE_STATE, (uint16_t)((a) - 0x5000)

/* A plain picture of one bit for each pixel, in the order of the screen, over the
 * mask in its pages: a set bit turns the byte over. `turned` is for a picture that
 * is upside down. */
static uint8_t plain[32];

static void plain_over(uint8_t page, uint8_t y)
{
    uint8_t *p, i, v, bit;

    window(page + (y >> 5));
    p = WINDOW + ((uint16_t)(y & 31) << 8);
    for (i = 0; i != 32; ++i) {
        v = plain[i];
        for (bit = 8; bit; --bit, v <<= 1, ++p)
            if (v & 128)
                *p = ~*p;
    }
}

#define UNPACKED PAGE_COLOURS       /* for a moment: 4096 bytes of it */

static void scene_make(uint8_t from_page, uint16_t offset, uint8_t page)
{
    uint8_t *to = WINDOW, y, v, n;
    const uint8_t *from;

    /* 0 and a count is a run of zeros. The packed bytes can go on in the next page. */
    from_page += offset >> 13;
    from = SOURCE + (offset & 0x1FFF);
    ZXN_NEXTREGA(REG_MMU2, from_page);
    window(UNPACKED);
    for (;;) {
        v = *from++;
        if (from == WINDOW) {
            ZXN_NEXTREGA(REG_MMU2, ++from_page);
            from = SOURCE;
        }
        if (v) {
            *to++ = v;
            continue;
        }
        n = *from++;
        if (from == WINDOW) {
            ZXN_NEXTREGA(REG_MMU2, ++from_page);
            from = SOURCE;
        }
        if (!n)
            break;
        do
            *to++ = 0;
        while (--n);
    }
    for (y = 0; y != 128; ++y) {
        window(UNPACKED);
        memcpy(plain, WINDOW + ((uint16_t)(y & 0xC0) << 5 | (uint16_t)(y & 7) << 8 | (y & 0x38) << 2), 32);
        plain_over(page, y);
    }
}

#define TILES 0xCB6E
#define PLAN  0xE267

static uint8_t turned(uint8_t v)
{
    v = v >> 4 | v << 4;
    v = (v & 0xCC) >> 2 | (v & 0x33) << 2;
    return (v & 0xAA) >> 1 | (v & 0x55) << 1;
}

/* The pitch: 16 x 11 tiles of 16 x 16, and the same turned by 180 degrees. */
static void pitch_make(void)
{
    static uint8_t map[16];
    uint8_t row, y, i, v;
    const uint8_t *p;

    for (row = 0; row != 11; ++row) {
        window(PAGE_HIGH + 1);
        memcpy(map, WINDOW + (PLAN - HIGH_FIRST - 0x2000) + row * 16, 16);
        for (y = 0; y != 16; ++y) {
            window(PAGE_HIGH);
            for (i = 0; i != 16; ++i) {
                p = WINDOW + (TILES - HIGH_FIRST) + (uint16_t)map[i] * 32 + y * 2;
                plain[(uint8_t)(i * 2)] = p[0];
                plain[(uint8_t)(i * 2 + 1)] = p[1];
            }
            plain_over(PAGE_PITCH, row * 16 + y);
            for (i = 0; i != 16; ++i) {
                v = turned(plain[i]);
                plain[i] = turned(plain[(uint8_t)(31 - i)]);
                plain[(uint8_t)(31 - i)] = v;
            }
            plain_over(PAGE_PITCH_2, 175 - (row * 16 + y));
        }
    }
}

/* --- the colours ------------------------------------------------------------------------ */

static const uint8_t look_sets[4] = { SET_ICONS, SET_OFFICE, SET_STUDIO, SET_PITCH };

static uint8_t register_read(uint8_t n)
{
    IO_NEXTREG_REG = n;
    return IO_NEXTREG_DAT;
}

/* The colours of each look go through the second palette of Layer 2, which does not
 * show, and come back from there. */
static void colours_read(void)
{
    uint8_t n, i, *p;

    for (n = 0; n != 4; ++n) {
        load_palette(SET_COMMON, RPC_SELECT_LAYER_2_PALETTE_1);
        load_palette(look_sets[n], RPC_SELECT_LAYER_2_PALETTE_1);
        ZXN_NEXTREG(REG_PALETTE_CONTROL, 0x50);
        window(PAGE_COLOURS);
        p = WINDOW + 512 * n;
        i = 0;
        do {
            ZXN_NEXTREGA(REG_PALETTE_INDEX, i);
            *p++ = register_read(REG_PALETTE_VALUE_8);
            *p++ = register_read(REG_PALETTE_VALUE_16) & 1;
        } while (++i);
    }
    /* what shows now */
    ZXN_NEXTREG(REG_PALETTE_CONTROL, 0x10);
    p = WINDOW + 0x1000;
    i = 0;
    do {
        ZXN_NEXTREGA(REG_PALETTE_INDEX, i);
        *p++ = register_read(REG_PALETTE_VALUE_8);
        *p++ = register_read(REG_PALETTE_VALUE_16) & 1;
    } while (++i);
    load_palette(SET_COMMON, RPC_SELECT_SPRITES_PALETTE_0);
    load_palette(SET_KIT, RPC_SELECT_SPRITES_PALETTE_0);
    ZXN_NEXTREG(REG_PALETTE_CONTROL, 0x10);
}

void files_start(void)
{
    uint8_t i;

    load_group(GROUP_MAIN);
    load_group(GROUP_HIGH);
    scenes_read();
    window(PAGE_STATE);
    memset(WINDOW, 0, 0x0FB4);
    part_copy(MAIN(0x5FB4), STATE(0x5FB4), 0x9000 - 0x5FB4);
    part_copy(MAIN(0xCE00), PAGE_TABLES, 0, 0xEE00 - 0xCE00);
    part_copy(MAIN(0xB4DB), STATE(0x5100), 136);
    part_copy(MAIN(0xB965), STATE(0x5190), 20);
    part_copy(MAIN(0xB9BD), STATE(0x51B0), 30);
    part_copy(MAIN(0xBA3A), STATE(0x51D0), 14);
    part_copy(MAIN(0xBA99), STATE(0x51E0), 4);
    part_copy(MAIN(0x9ACD), STATE(0x51E8), 4);
    part_copy(MAIN(0xB096), STATE(0x51F0), 15);
    scene_make(MAIN(0xE564), PAGE_OFFICE);
    scene_make(PAGE_HIGH, 0, PAGE_STUDIO);
    pitch_make();
    ZXN_NEXTREG(REG_MMU2, PAGE_SYSTEM);
    colours_read();
    rom_out();

    ZXN_NEXTREG(REG_SPRITE_LAYER_SYSTEM, 0x43);     /* sprites on, over Layer 2 and the border, the first on top */
    ZXN_NEXTREG(REG_GLOBAL_TRANSPARENCY_COLOR, 0xE3);
    ZXN_NEXTREG(REG_SPRITE_TRANSPARENCY_INDEX, 0xE3);
    ZXN_NEXTREG(REG_FALLBACK_COLOR, 0);
    sprites_off();
    for (i = 0; i != 8; ++i)
        pattern(i, PIC_POINTER_P0 + i, 0, 16, 16);
}

/* --- the saved game ----------------------------------------------------------------------- *
 *
 * A mark, a sum, and the bytes that the original puts on tape. */

#define SAVE_FIRST 0x5FB4
#define SAVE_SIZE  0x2B07

static const char save_name[] = "MatchOfTheDay.sav";

static struct {
    char mark[4];
    uint16_t sum;
} head;

static uint16_t sum_of(void)
{
    const uint8_t *p = AT(SAVE_FIRST);
    uint16_t n = SAVE_SIZE, s = 0;

    for (; n; --n)
        s = (s << 1 | s >> 15) + *p++;
    return s;
}

/* The state is in two pages. A file call reads and writes it through MMU3. */
static uint8_t state_move(uint8_t f, uint8_t write)
{
    uint16_t n = 0x7000 - SAVE_FIRST;

    window(PAGE_STATE);
    if ((write ? esx_f_write(f, WINDOW + SAVE_FIRST - 0x5000, n) : esx_f_read(f, WINDOW + SAVE_FIRST - 0x5000, n)) != n)
        return 1;
    n = SAVE_SIZE - n;
    window(PAGE_STATE + 1);
    return (write ? esx_f_write(f, WINDOW, n) : esx_f_read(f, WINDOW, n)) != n;
}

uint8_t game_save(void)
{
    uint8_t f, bad = 1;

    memcpy(head.mark, "MOTD", 4);
    head.sum = sum_of();
    rom_in();
    errno = 0;
    f = esx_f_open(save_name, ESX_MODE_W | ESX_MODE_OPEN_CREAT_TRUNC);
    if (f != 0xFF && !errno) {
        bad = esx_f_write(f, &head, sizeof head) != sizeof head || state_move(f, 1);
        esx_f_close(f);
    }
    rom_out();
    return bad;
}

/* A file that is not good leaves the game as it is: the state goes to a spare place
 * first. */
uint8_t game_load(void)
{
    uint8_t f, bad = 1, spare = spare_page();

    part_copy(PAGE_STATE, 0, spare, 0, 0x4000);
    rom_in();
    errno = 0;
    f = esx_f_open(save_name, ESX_MODE_R | ESX_MODE_OPEN_EXIST);
    if (f != 0xFF && !errno) {
        bad = esx_f_read(f, &head, sizeof head) != sizeof head || memcmp(head.mark, "MOTD", 4) || state_move(f, 0);
        esx_f_close(f);
    }
    rom_out();
    if (!bad && sum_of() == head.sum)
        return 0;
    part_copy(spare, 0, PAGE_STATE, 0, 0x4000);
    return 1;
}
