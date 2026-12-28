/* The tilemap: the score, the clock, the lives, the cans and the logo, and the
 * backdrop behind the course. A text over the course is in sprites. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "copper/copper.h"
#include "rules/rules.h"
#include "spooge.h"
#include "view/inside.h"

#define MAP         0x6000
#define CELL(x, y)  ((uint16_t *)(MAP + (((uint16_t)(y) * 40 + (x)) << 1)))
/* A cell of the 256 x 192 area. */
#define PANEL(x, y) CELL((x) + 4, (y) + 4)

/* Tiles of the panel. The backdrop's come after them. */
#define T_DIGIT     1           /* 10 x 2: the upper half, then the lower */
#define T_SMALL     21          /* 10 */
#define T_HEAD      31          /* 2 x 2 */
#define T_CAN       35          /* 2 x 2 */
#define T_BAR       39          /* 8 x 2: 1 to 8 pixels, the upper half, then the lower */
#define T_LOGO      55          /* 9 x 5 */
#define T_SCENE     104

/* Their palettes, 16 colours each. The backdrop has 8 to 15. */
#define C_ONE       0
#define C_TWO       1
#define C_TIME      2
#define C_LOGO      3
#define C_HEAD_ONE  4
#define C_HEAD_TWO  5
#define C_CAN       6
#define C_BAR       7

void items_draw(void);

/* --- tiles -----------------------------------------------------------------*/

/* 8 x 8 pixels of a picture to a tile. Rows after `high` are nothing. */
static void tile_from(uint8_t tile, const uint8_t *from, uint16_t row, uint8_t high)
{
    uint8_t *to = AT(WIN_TO + ((uint16_t)tile << 5)), x, y;

    ZXN_WRITE_MMU0(PAGE_TILES);
    for (y = 8; y; --y) {
        for (x = 4; x; --x) {
            if (high) {
                *to = from[0] << 4 | (from[1] & 0x0F);
                from += 2;
            } else {
                *to = CLEAR4 * 0x11;
            }
            ++to;
        }
        if (high) {
            from += row - 8;
            --high;
        }
    }
}

static void picture_tiles(uint16_t pic, uint8_t tile, uint8_t cols, uint8_t rows)
{
    pic_t p;
    uint8_t c, r;
    const uint8_t *from;

    pic_get(pic, &p);
    ZXN_WRITE_MMU1(p.page);
    from = AT(WIN_FROM + p.off);
    for (r = 0; r != rows; ++r)
        for (c = 0; c != cols; ++c)
            tile_from(tile++, from + (c << 3) + (uint16_t)p.w * (r << 3), p.w, (r << 3) + 8 > p.h ? p.h - (r << 3) : 8);
}

/* 16 colours of a set of sprites, for a picture that is in the panel too. */
static void colours_copy(uint8_t from, uint8_t to)
{
    uint8_t n, a, b;

    for (n = 0; n != 16; ++n) {
        ZXN_WRITE_REG(0x43, PAL_SPRITES);
        ZXN_WRITE_REG(0x40, from + n);
        a = ZXN_READ_REG(0x41);
        b = ZXN_READ_REG(0x44) & 1;
        palette_put(PAL_TILES, (to << 4) + n, a | (uint16_t)b << 8);
    }
}

static void colours_shade(uint8_t to, uint8_t colour)
{
    uint8_t n;

    to <<= 4;
    for (n = 0; n != 16; ++n)
        palette_put(PAL_TILES, to + n, shade9(colour, n & 7));
}

/* The copper scrolls the backdrop, and nothing else of the tilemap. */
static const uint16_t list[] = {
    SP_COPPER_WAIT(PLAY_TOP - 1, 40), SP_COPPER_MOVE(0x2F, 0), SP_COPPER_MOVE(0x30, 0),
    SP_COPPER_WAIT(PLAY_TOP + 111, 40), SP_COPPER_MOVE(0x2F, 0), SP_COPPER_MOVE(0x30, 0),
    SP_COPPER_HALT
};

static void cells(uint8_t x, uint8_t y, uint8_t tile, uint8_t colours, uint8_t wide, uint8_t high)
{
    uint8_t c, r;
    uint16_t *p;

    for (r = 0; r != high; ++r) {
        p = PANEL(x, y + r);
        for (c = wide; c; --c)
            *p++ = (uint16_t)colours << 12 | tile++;
    }
}

void panel_start(void)
{
    uint8_t n, k;
    figure_t f;
    static uint8_t bar[128];

    ZXN_WRITE_REG(0x6E, 0x20);                  /* the map at 0x6000 of bank 5 */
    ZXN_WRITE_REG(0x6F, 0x80);                  /* the tiles at the start of bank 7 */
    ZXN_WRITE_REG(0x6C, 0x00);
    ZXN_WRITE_REG(0x2F, 0);
    ZXN_WRITE_REG(0x30, 0);
    ZXN_WRITE_REG(0x31, 0);
    ZXN_WRITE_MMU0(PAGE_TILES);
    memset(AT(WIN_TO), CLEAR4 * 0x11, 32);
    memset(AT(MAP), 0, 2560);

    picture_tiles(PIC_FONT_DIGITS, T_DIGIT, 10, 2);
    picture_tiles(PIC_FONT_SMALL, T_SMALL, 10, 1);
    picture_tiles(PIC_FIGURES_SKATE0, T_HEAD, 2, 2);
    picture_tiles(PIC_ICONS_T05, T_CAN, 2, 2);
    picture_tiles(PIC_FIGURES_LOGO, T_LOGO, 9, 5);
    for (n = 0; n != 8; ++n) {
        for (k = 0; k != 128; ++k)
            bar[k] = (k & 7) <= n && k >= 40 && k < 88 ? 12 - (k >> 3) : CLEAR4;
        tile_from(T_BAR + n, bar, 8, 8);
        tile_from(T_BAR + 8 + n, bar + 64, 8, 8);
    }

    colours_shade(C_ONE, 5);
    colours_shade(C_TWO, 6);
    colours_shade(C_TIME, 4);
    colours_shade(C_LOGO, 4);
    colours_shade(C_BAR, 2);
    figure_get(PIC_FIGURES_SKATE0, &f);
    colours_copy(f.colours, C_HEAD_ONE);
    colours_copy(f.colours, C_HEAD_TWO);
    figure_get(PIC_ICONS_T05, &f);
    colours_copy(f.colours, C_CAN);

    sp_copper_mode(SP_COPPER_STOP);
    sp_copper_load(0, list, sizeof list / sizeof list[0]);
    sp_copper_mode(SP_COPPER_FRAME);
}

/* --- the backdrop ----------------------------------------------------------
 *
 * tools/art/scenes.py makes data/scenes.bin: for each level the address of its
 * scene, from the start of the file. A scene is: how many tiles, 0, the 8
 * palettes of 16 colours in 2 bytes, 40 x 14 cells of a tile and an attribute,
 * then the tiles, 32 bytes each. */

static const uint8_t *scene_open(uint16_t *left)
{
    uint16_t at;

    ZXN_WRITE_MMU1(PAGE_SCENES);
    at = *(uint16_t *)AT(WIN_FROM + ((uint16_t)level << 1));
    *left = 0x2000 - (at & 0x1FFF);
    ZXN_WRITE_MMU1(PAGE_SCENES + (uint8_t)(at >> 13));
    return AT(WIN_FROM + (at & 0x1FFF));
}

static void scene_copy(uint8_t *to, uint16_t skip, uint16_t length)
{
    uint16_t left, at, part;

    ZXN_WRITE_MMU1(PAGE_SCENES);
    at = *(uint16_t *)AT(WIN_FROM + ((uint16_t)level << 1)) + skip;
    while (length) {
        ZXN_WRITE_MMU1(PAGE_SCENES + (uint8_t)(at >> 13));
        left = 0x2000 - (at & 0x1FFF);
        part = length < left ? length : left;
        memcpy(to, AT(WIN_FROM + (at & 0x1FFF)), part);
        to += part;
        at += part;
        length -= part;
    }
}

static void scene_cells(void)
{
    scene_copy((uint8_t *)CELL(0, 6), 2 + 256, 40 * 14 * 2);
}

void panel_night(uint8_t on)
{
    if (on)
        memset(CELL(0, 6), 0, 40 * 14 * 2);
    else
        scene_cells();
}

void panel_level(void)
{
    static uint8_t colours[256];
    uint8_t n = 0;
    uint16_t *c = (uint16_t *)colours;

    scene_copy(colours, 0, 2);
    n = colours[0];
    ZXN_WRITE_MMU0(PAGE_TILES);
    scene_copy(AT(WIN_TO + ((uint16_t)T_SCENE << 5)), 2 + 256 + 1120, (uint16_t)n << 5);
    scene_copy(colours, 2, 256);
    for (n = 128; n; ++n)
        palette_put(PAL_TILES, n, *c++);

    memset(CELL(0, 0), 0, 6 * 80);
    memset(CELL(0, 20), 0, 12 * 80);
    cells(11, 17, T_LOGO, C_LOGO, 9, 5);
    cells(1, 20, T_CAN, C_CAN, 2, 2);
    cells(23, 20, T_CAN, C_CAN, 2, 2);
    panel_night(1);
}

/* --- the numbers -----------------------------------------------------------*/

static void digit(uint8_t x, uint8_t n, uint8_t colours)
{
    uint16_t v = (uint16_t)colours << 12 | (T_DIGIT + n);

    *PANEL(x, 0) = v;
    *PANEL(x, 1) = v + 10;
}

static void lives(uint8_t x, uint8_t n, uint8_t colours)
{
    uint8_t k;

    for (k = 0; k != 4; ++k, x += 2)
        if (k < n)
            cells(x, 22, T_HEAD, colours, 2, 2);
        else
            memset(PANEL(x, 22), 0, 4), memset(PANEL(x, 23), 0, 4);
}

static void bar(uint8_t x, uint8_t n)
{
    uint8_t k, part;

    for (k = 0; k != 7; ++k, ++x) {
        part = n > 8 ? 8 : n;
        n -= part;
        *PANEL(x, 20) = part ? (uint16_t)C_BAR << 12 | (T_BAR - 1 + part) : 0;
        *PANEL(x, 21) = part ? (uint16_t)C_BAR << 12 | (T_BAR + 7 + part) : 0;
    }
}

void panel_draw(uint8_t what)
{
    uint8_t n;

    if (what & P_SCORE)
        for (n = 0; n != 7; ++n) {
            digit(n, panel.score[0][n], C_ONE);
            digit(23 + n, panel.score[1][n], C_TWO);
        }
    if (what & P_TIME) {
        digit(13, panel.time[0], C_TIME);
        digit(15, panel.time[1], C_TIME);
        digit(16, panel.time[2], C_TIME);
        *PANEL(17, 0) = (uint16_t)C_TIME << 12 | (T_SMALL + panel.time[3]);
    }
    if (what & P_LIVES) {
        lives(1, panel.lives[0], C_HEAD_ONE);
        lives(23, panel.lives[1], C_HEAD_TWO);
    }
    if (what & P_CANS) {
        bar(3, panel.cans[0]);
        bar(25, panel.cans[1]);
    }
    if (what & P_ITEMS)
        items_draw();
}

/* --- a text over the course ------------------------------------------------*/

void world_text(uint8_t phase)
{
    static uint8_t glyph[112], rows[14], pattern[128];
    uint8_t n, r, x, *p;
    const uint8_t *g;

    glyph_rows(phase, rows);
    for (n = 0; n != 8; ++n)
        palette_put(PAL_SPRITES, 0xF0 + n, shade9(text_colour, n));
    for (n = 0; n != 12; ++n) {
        if (!text_copy[n])
            break;
        glyph_get(text_copy[n], glyph);
        memset(pattern, CLEAR4 * 0x11, sizeof pattern);
        for (r = 0; r != 14; ++r) {
            if (rows[r] == 0xFF)
                continue;
            g = glyph + (rows[r] << 3);
            p = pattern + (r << 3);
            for (x = 4; x; --x, g += 2)
                *p++ = g[0] << 4 | (g[1] & 0x0F);
        }
        patterns_from(pattern, PAT_TEXT + n, 128);
        sprite_put(SPR_TEXT + n, text_x + 32 + (n << 3), text_y + 32, PAT_TEXT + n, 0xF0);
    }
    for (; n != 12; ++n)
        attributes[(uint16_t)(SPR_TEXT + n) * 5 + 3] = 0x40;
}

void world_text_off(void)
{
    uint8_t n;

    for (n = 0; n != 12; ++n)
        attributes[(uint16_t)(SPR_TEXT + n) * 5 + 3] = 0x40;
}
