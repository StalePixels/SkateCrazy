/* The way into the bank, and the sprites. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <z80.h>

#include "mem/mem.h"
#include "copper/copper.h"
#include "spooge.h"
#include "view/inside.h"

uint8_t attributes[128 * 5];

/* x is from the left of the whole display, 0 to 319. */
void sprite_put(uint8_t n, uint16_t x, uint8_t y, uint8_t pattern, uint8_t flags)
{
    uint8_t *a = attributes + (uint16_t)n * 5;

    *a++ = (uint8_t)x;
    *a++ = y;
    *a++ = flags | (uint8_t)(x >> 8);
    *a++ = 0xC0 | pattern >> 1;
    *a = pattern & 1 ? 0xC0 : 0x80;
}

static void pattern_select(uint8_t n)
{
    z80_outp(0x303B, (n >> 1) | (n & 1 ? 0x80 : 0));
}

void patterns_from(const uint8_t *from, uint8_t first, uint16_t bytes)
{
    pattern_select(first);
    while (bytes >= 128) {
        z80_otir((void *)from, 0x5B, 128);
        from += 128;
        bytes -= 128;
    }
    if (bytes)
        z80_otir((void *)from, 0x5B, (uint8_t)bytes);
}

void pattern_fill(uint8_t bytes)
{
    while (bytes--)
        z80_outp(0x5B, CLEAR4 * 0x11);
}

void pack(uint8_t *to, const uint8_t *from, uint8_t row, uint8_t wide, uint8_t high)
{
    uint8_t x, y, v;
    const uint8_t *p;

    for (y = 0; y != 16; ++y) {
        p = from;
        for (x = 0; x != 16; x += 2) {
            if (y >= high || x >= wide) {
                *to++ = CLEAR4 * 0x11;
                continue;
            }
            v = *p++ << 4;
            *to++ = v | (*p++ & 0x0F);
        }
        from += row;
    }
}

void figure_get(uint16_t pic, figure_t *f)
{
    pic_t p;
    const uint8_t *s;
    uint16_t n;

    pic_get(pic, &p);
    f->page = p.page;
    f->at = p.off;
    f->w = (uint8_t)p.w;
    f->h = (uint8_t)p.h;
    ZXN_WRITE_MMU1(p.page);
    s = AT(WIN_FROM + p.off);
    n = p.w * p.h;
    /* All pixels are in one set of 16 colours. */
    while (n && *s == PIC_TRANSPARENT) {
        ++s;
        --n;
    }
    f->colours = n ? *s & 0xF0 : 0;
}

/* --- the layers ------------------------------------------------------------*/

static void layers(uint8_t on)
{
    ZXN_WRITE_REG(0x68, 0x80);                  /* no ULA screen */
    /* sprites, then Layer 2, then the tilemap; sprite 0 on top; the clip window */
    ZXN_WRITE_REG(0x15, on ? 0x41 : 0x40);
    ZXN_WRITE_REG(0x6B, on ? 0x80 : 0x00);
    ZXN_WRITE_REG(0x69, on ? 0x80 : 0x00);
}

static void start(void)
{
    uint8_t n;

    layers(0);
    memset(attributes, 0, sizeof attributes);
    for (n = 0; n != 128; ++n)
        attributes[(uint16_t)n * 5 + 3] = 0x40;
    attributes_out();
    ZXN_WRITE_REG(0x4B, CLEAR4);                /* no colour for a sprite */
    ZXN_WRITE_REG(0x4C, CLEAR4);                /* nor for the tilemap */
    ZXN_WRITE_REG(0x4A, 0x00);
    ZXN_WRITE_REG(0x14, 0xE3);
    ZXN_WRITE_REG(0x1C, 0x0F);                  /* all clip windows from their start */
    ZXN_WRITE_REG(0x19, 0);
    ZXN_WRITE_REG(0x19, 255);
    ZXN_WRITE_REG(0x19, PLAY_TOP);
    ZXN_WRITE_REG(0x19, PLAY_TOP + 111);
    ZXN_WRITE_REG(0x1B, 16);
    ZXN_WRITE_REG(0x1B, 143);
    ZXN_WRITE_REG(0x1B, 32);
    ZXN_WRITE_REG(0x1B, 223);
    world_start();
    panel_start();
}

void *view_entry(void *v)
{
    uint8_t what = (uint8_t)(uint16_t)v;

    switch (what) {
    case V_START:
        start();
        break;
    case V_LEVEL:
        world_level();
        panel_level();
        break;
    case V_LIFE:
        world_life();
        break;
    case V_PASS:
        world_pass();
        break;
    case V_MAKE:
        world_make(view_n);
        break;
    case V_SHOW:
        world_show();
        break;
    case V_FIGURE:
        world_figure();
        break;
    case V_NO_FIGURE:
        world_nothing(view_n);
        break;
    case V_PANEL:
        panel_draw(view_n);
        break;
    case V_TEXT:
        world_text(view_n);
        break;
    case V_TEXT_OFF:
        world_text_off();
        break;
    case V_OFF:
        layers(0);
        break;
    case V_ON:
        layers(1);
        break;
    case V_NIGHT:
        if (view_n) {
            world_nothing(0);
            layers(1);
            ZXN_WRITE_REG(0x69, 0x00);
        }
        panel_night(view_n);
        break;
    }
    return 0;
}
