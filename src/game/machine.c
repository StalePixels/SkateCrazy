/* The interrupt, time, keys, and the original's memory. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "irq/irq.h"
#include "mem/mem.h"
#include "game/game.h"
#include "rules/rules.h"
#include "spooge.h"

volatile uint8_t frames;
uint8_t sixty, step_part;
uint8_t controls = 1;           /* a joystick: the original finds the one of the Next */
uint16_t shown, missed;

static uint8_t vectors[63];     /* 32-byte aligned, inside this */
static uint8_t tick_part;

static void frame_over(void)
{
    ++frames;
    if (sixty) {
        tick_part += 5;
        if (tick_part < 6)
            return;
        tick_part -= 6;
    }
    sound_tick();
}

void machine_on(void)
{
    sixty = sp_video_is_60hz();
    step_part = sixty ? 5 : 6;
    sp_irq_im2_on((void *)(((uint16_t)vectors + 31) & 0xFFE0), frame_over);
}

/* --- time ------------------------------------------------------------------*/

void wait_frame(void)
{
    uint8_t f = frames;

    while (f == frames)
        ;
}

void wait_steps(uint8_t n)
{
    uint16_t parts = (uint16_t)n * 6;

    while (parts >= step_part) {
        wait_frame();
        parts -= step_part;
    }
}

/* --- memory ----------------------------------------------------------------*/

void rom_back(void)
{
    ZXN_WRITE_MMU0(0xFF);
    ZXN_WRITE_MMU1(0xFF);
}

uint8_t load(uint8_t group)
{
    uint8_t r;

    rom_back();
    /* The import takes slots 2 and 3, and the second set of registers. */
    r = load_group(group);
    if (r != SPO_OK) {
        ZXN_NEXTREG(REG_FALLBACK_COLOR, 0xE0);
        for (;;)
            ;
    }
    return r;
}

/* The original's blocks: first address, last address, page. */
static const struct { uint16_t first, last; uint8_t page; } blocks[] = {
    { 0x7300, 0xBDFF, DATA_MAIN },
    { 0x6600, 0x71FF, DATA_MAP1 },
    { 0xBF00, 0xD5FF, DATA_SET1 },
    { 0xD600, 0xEDFF, DATA_FIGURES },
    { 0xF100, 0xF4FF, DATA_SOUND },
};

void orig_copy(void *to, uint16_t at, uint16_t length)
{
    uint8_t n = 0, *d = to;
    uint16_t part;

    while (at < blocks[n].first || at > blocks[n].last)
        ++n;
    at -= blocks[n].first;
    while (length) {
        ZXN_WRITE_MMU1(blocks[n].page + (uint8_t)(at >> 13));
        part = 0x2000 - (at & 0x1FFF);
        if (part > length)
            part = length;
        memcpy(d, AT(WIN_FROM + (at & 0x1FFF)), part);
        d += part;
        at += part;
        length -= part;
    }
}

/* --- the stick -------------------------------------------------------------*/

uint8_t key_row(uint8_t high)
{
    return ~z80_inp((uint16_t)high << 8 | 0xFE) & 0x1F;
}

static uint8_t stick_now(void)
{
    uint8_t v, r = 0;

    switch (controls) {
    case 0:                     /* 6 7 8 9 0 */
        v = key_row(0xEF);
        if (v & 0x10) r |= STICK_LEFT;
        if (v & 0x08) r |= STICK_RIGHT;
        if (v & 0x04) r |= STICK_DOWN;
        if (v & 0x02) r |= STICK_UP;
        if (v & 0x01) r |= STICK_FIRE;
        break;
    case 1:
        v = z80_inp(0x001F);
        if (v & 0x02) r |= STICK_LEFT;
        if (v & 0x01) r |= STICK_RIGHT;
        if (v & 0x04) r |= STICK_DOWN;
        if (v & 0x08) r |= STICK_UP;
        if (v & 0x10) r |= STICK_FIRE;
        break;
    case 2:                     /* 5 6 8 0. The original takes 8 for up too */
        v = key_row(0xEF);
        if (key_row(0xF7) & 0x10) r |= STICK_LEFT;
        if (v & 0x04) r |= STICK_RIGHT | STICK_UP;
        if (v & 0x10) r |= STICK_DOWN;
        if (v & 0x01) r |= STICK_FIRE;
        break;
    default:                    /* H J K, L, Q 1, A Z, SPACE M N B */
        v = key_row(0xBF);
        if (v & 0x1C) r |= STICK_LEFT;
        if (v & 0x02) r |= STICK_RIGHT;
        if ((key_row(0xFB) | key_row(0xF7)) & 0x01) r |= STICK_UP;
        if (key_row(0xFD) & 0x01 || key_row(0xFE) & 0x02) r |= STICK_DOWN;
        if (key_row(0x7F) & 0x1D) r |= STICK_FIRE;
    }
    return r;
}

uint8_t stick(void)
{
    return stick_now();
}

/* The original looks for a turn of the stick only while it shows a picture: for
 * some 12 milliseconds, once a pass. A turn is a new direction with the one before
 * it still down at the last look: up then right, right then down, down then left,
 * left then up. This looks for as long, in a frame with nothing else to do. */
#define LOOK_LINES  187         /* 12 ms in video lines */

uint8_t stick_turns(void)
{
    uint8_t before = 0, now, fresh, found = 0, f = frames, line, last, lines = 0;

    last = ZXN_READ_REG(0x1F);
    while (lines < LOOK_LINES && f == frames) {
        now = stick_now();
        fresh = now & ~before;
        if ((fresh & STICK_RIGHT && before & STICK_UP) ||
            (fresh & STICK_DOWN && before & STICK_RIGHT) ||
            (fresh & STICK_LEFT && before & STICK_DOWN) ||
            (fresh & STICK_UP && before & STICK_LEFT))
            found = 1;
        before = now;
        line = ZXN_READ_REG(0x1F);
        /* The line goes back to 0 at the end of the picture. */
        if (line > last && (uint8_t)(line - last) < 64)
            lines += line - last;
        last = line;
    }
    return found;
}

/* --- keys for the menus ----------------------------------------------------*/

uint8_t any_key(void)
{
    if (~z80_inp(0x00FE) & 0x1F)
        return 1;
    return controls == 1 && z80_inp(0x001F) & 0x1F;
}

uint8_t digit_key(void)
{
    uint8_t v = key_row(0xF7), n;

    for (n = 1; n != 5; ++n, v >>= 1)
        if (v & 1)
            return n;
    return 0;
}

void keys_up(void)
{
    while (any_key())
        ;
}

void key_wait(void)
{
    keys_up();
    while (!any_key())
        ;
}
