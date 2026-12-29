/* The start of a career: the controls and the team. */
#include "game.h"

#define TEXT_WAIT     0xD1CC
#define TEXT_TITLE    0xD1DF
#define TEXT_CONTROLS 0xD298
#define TEXT_CHOOSE   0xD2E1

static void controls_ask(void)
{
    uint8_t n;

    screen_new(LOOK_DESK, THEME_BLACK);
    boxes(32, 2);
    text(TABLE(TEXT_TITLE));
    text(TABLE(TEXT_CONTROLS));
    screen_show();
    do {
        frame();
        n = number_key();
    } while (!n || n == 5);
    controls = n;
}

static void team_show(void)
{
    ink = TINT_YELLOW;
    text_at(0x40, 0x5E, (const uint8_t *)team_name(ours), 16);
    ink = TINT_WHITE;
}

void *ui_start(void)
{
    static uint16_t seed;
    const uint8_t *b = BOXES + 4 * 2;

    controls_ask();
    /* the time that the player took */
    seed = ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_L) << 8;
    do {
        ++seed;
        keys_read();
    } while (number_key());
    M16(0x88ED) = seed;
    M16(0x88EF) = seed >> 3;

    screen_new(LOOK_DESK, THEME_BLACK);
    text(TABLE(TEXT_WAIT));
    screen_show();
    RULE(game_new);

    screen_new(LOOK_DESK, THEME_RED);
    text(TABLE(TEXT_TITLE));
    boxes(0, 6);
    text(TABLE(TEXT_CHOOSE));
    ours = 61;
    team_show();
    screen_show();
    point_low = 0;
    point_shape = POINT_CROSS;
    for (;;) {
        if (!point_move())
            continue;
        if (point_y >> 3 == 0x0E) {
            if (point_x >> 3 >= 9 && point_x >> 3 < 0x15)
                break;
            continue;
        }
        if (point_x < 0xBA || point_x >= 0xC8)
            continue;
        if (point_y >= 0x48 && point_y < 0x52 && ours != 61)
            --ours;
        else if (point_y >= 0x64 && point_y < 0x76 && ours != 80)
            ++ours;
        else
            continue;
        panel(b[0], b[1], (uint16_t)b[2] * 8, b[3], C_PAPER + 1);
        team_show();
    }
    return 0;
}
