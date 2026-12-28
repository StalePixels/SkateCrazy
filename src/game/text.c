/* The letters of the original, for the panel, the course and the screens. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "game/game.h"
#include "spooge.h"

#define TURNS       0x7977      /* 6 phases of 16 bytes: bit 7 shows the row, the rest is the step */

static uint8_t turns[96];
static pic_t letters, digits;
uint8_t text_x, text_y;

void text_on(void)
{
    orig_copy(turns, TURNS, sizeof turns);
    pic_get(PIC_FONT_LETTERS, &letters);
    pic_get(PIC_FONT_DIGITS, &digits);
}

void glyph_get(char c, uint8_t *to)
{
    const pic_t *p = &letters;
    const uint8_t *from;
    uint8_t n;

    if (c >= '0' && c <= '9') {
        p = &digits;
        n = c - '0';
    } else if (c >= 'A' && c <= 'Z') {
        n = c - 'A';
    } else {
        memset(to, PIC_TRANSPARENT, GLYPH_WIDE * GLYPH_HIGH);
        return;
    }
    ZXN_WRITE_MMU1(p->page);
    from = AT(WIN_FROM + p->off + (n << 3));
    for (n = GLYPH_HIGH; n; --n) {
        memcpy(to, from, GLYPH_WIDE);
        to += GLYPH_WIDE;
        from += p->w;
    }
}

void glyph_rows(uint8_t phase, uint8_t *rows)
{
    uint8_t n, row = 0, up = 0;
    const uint8_t *t;

    if (phase >= 5) {
        phase = 10 - phase;
        up = 1;
        row = GLYPH_HIGH - 1;
    }
    t = turns + (phase << 4);
    for (n = GLYPH_HIGH; n; --n, ++t) {
        *rows++ = *t & 0x80 && row < GLYPH_HIGH ? row : 0xFF;
        if (up)
            row -= *t & 0x7F;
        else
            row += *t & 0x7F;
    }
}

void text_get(uint16_t at)
{
    uint8_t n, buf[25];

    orig_copy(buf, at, sizeof buf);
    text_x = buf[0];
    text_y = 127 - buf[1];
    for (n = 0; n != 22 && buf[n + 2] != '|'; ++n)
        text_copy[n] = buf[n + 2];
    text_copy[n] = 0;
}

/* --- colours ---------------------------------------------------------------*/

uint16_t shade9(uint8_t colour, uint8_t shade)
{
    uint8_t on = 3 + (shade >> 1) + (shade > 5), off = shade > 5 ? shade - 4 : 0;
    uint8_t r = colour & 2 ? on : off, g = colour & 4 ? on : off, b = colour & 1 ? on : off;

    if (r > 7) r = 7;
    if (g > 7) g = 7;
    if (b > 7) b = 7;
    return (uint8_t)(r << 5 | g << 2 | b >> 1) | (uint16_t)(b & 1) << 8;
}

void palette_put(uint8_t select, uint8_t index, uint16_t colour)
{
    ZXN_WRITE_REG(0x43, select);
    ZXN_WRITE_REG(0x40, index);
    ZXN_WRITE_REG(0x44, (uint8_t)colour);
    ZXN_WRITE_REG(0x44, (uint8_t)(colour >> 8));
}

void palette_front(void)
{
    uint8_t n, a, b;

    for (n = 0; n != 128; ++n) {
        ZXN_WRITE_REG(0x43, PAL_L2);
        ZXN_WRITE_REG(0x40, n);
        a = ZXN_READ_REG(0x41);
        b = ZXN_READ_REG(0x44) & 1;
        palette_put(PAL_L2, n + 128, a | (uint16_t)(b | 0x80) << 8);
    }
    palette_put(PAL_L2, PIC_TRANSPARENT, PIC_TRANSPARENT);
}

void palette_text(void)
{
    uint8_t n;

    for (n = 0; n != 128; ++n)
        palette_put(PAL_L2, n + 128, shade9(n >> 3 & 7, n & 7));
}
