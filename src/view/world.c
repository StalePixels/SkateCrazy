/* The course: the ring of tiles, and the sprites of all that moves. A picture is
 * somewhere between the last two states of the rules. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <z80.h>

#include "mem/mem.h"
#include "copper/copper.h"
#include "rules/rules.h"
#include "spooge.h"
#include "view/inside.h"

/* --- pictures --------------------------------------------------------------*/

/* The skater's pictures as patterns, in PAGE_SKATER, 6 for each: 3 across and 2
 * down. Those up to 32 pixels wide leave the last column empty. */
#define FRAMES 34
static uint8_t frame_slot[FRAMES];      /* which one, from 1 */
static uint8_t frame_wide[FRAMES], frame_high[FRAMES];
static uint8_t skater_colours;

static uint8_t tile_page[TILES];
static uint16_t tile_at[TILES];

static uint8_t thing_pattern[THING_KINDS][128];
static uint8_t thing_colours[THING_KINDS];
static uint8_t body_first[BODY_KINDS], body_colours[BODY_KINDS];
static uint8_t coin_colours[5], smoke_colours, can_colours, ball_colours;
static uint8_t item_colours[10];

static uint8_t buffer[768];

static const struct { uint8_t frame; uint16_t pic; } figures[] = {
    { 0x00, PIC_FIGURES_SKATE0 }, { 0x02, PIC_FIGURES_SKATE2 }, { 0x04, PIC_FIGURES_SKATE4 },
    { 0x06, PIC_FIGURES_SKATE6 }, { 0x07, PIC_FIGURES_SKATE7 }, { 0x08, PIC_FIGURES_TRIP8 },
    { 0x09, PIC_FIGURES_TRIP9 }, { 0x0A, PIC_FIGURES_SPINA }, { 0x0B, PIC_FIGURES_HOPB },
    { 0x0C, PIC_FIGURES_FALLC }, { 0x0D, PIC_FIGURES_FALLD }, { 0x0E, PIC_FIGURES_SPINE },
    { 0x0F, PIC_FIGURES_DUCKF }, { 0x10, PIC_FIGURES_THROW10 }, { 0x1F, PIC_FIGURES_SPIN1F },
    { 0x20, PIC_FIGURES_SPIN20 }
};

/* A picture to patterns, column by column in each row of 16. */
static void figure_pack(const figure_t *f, uint8_t *to, uint8_t cols, uint8_t rows)
{
    uint8_t c, r, w, h;
    const uint8_t *from = AT(WIN_FROM + f->at);

    for (r = 0; r != rows; ++r) {
        h = r << 4;
        h = f->h > h ? f->h - h : 0;
        for (c = 0; c != cols; ++c, to += 128) {
            w = c << 4;
            w = f->w > w ? f->w - w : 0;
            pack(to, from + (c << 4) + (uint16_t)f->w * (r << 4), f->w, w, h);
        }
    }
}

static uint8_t figure_up(uint16_t pic, uint8_t pattern, uint8_t cols, uint8_t rows)
{
    figure_t f;

    figure_get(pic, &f);
    figure_pack(&f, buffer, cols, rows);
    patterns_from(buffer, pattern, (uint16_t)(cols * rows) << 7);
    return f.colours;
}

static uint8_t skater_page(uint8_t slot)
{
    return PAGE_SKATER + (slot > 9);
}

static uint8_t *skater_at(uint8_t slot)
{
    if (slot > 9)
        slot -= 9;
    return AT((uint16_t)(slot - 1) * 768);
}

void world_start(void)
{
    uint8_t n, slot;
    figure_t f;

    for (n = 0; n != sizeof figures / sizeof figures[0]; ++n) {
        slot = n + 1;
        figure_get(figures[n].pic, &f);
        frame_slot[figures[n].frame] = slot;
        frame_wide[figures[n].frame] = f.w;
        frame_high[figures[n].frame] = f.h;
        skater_colours = f.colours;
        figure_pack(&f, buffer, 3, 2);
        ZXN_WRITE_MMU0(skater_page(slot));
        memcpy(WIN_TO + skater_at(slot), buffer, 768);
    }
    for (n = 0; n != 4; ++n)
        coin_colours[n + 1] = figure_up(PIC_FIGURES_COIN10 + n, PAT_COINS + (n << 1), 2, 1);
    smoke_colours = figure_up(PIC_FIGURES_SMOKE19, PAT_SMOKE, 1, 1);
    figure_up(PIC_FIGURES_SMOKE1B, PAT_SMOKE + 1, 1, 1);
    figure_up(PIC_FIGURES_SMOKE1D, PAT_SMOKE + 2, 1, 1);
    can_colours = figure_up(PIC_ICONS_T05, PAT_CAN, 1, 1);
    ball_colours = figure_up(PIC_ICONS_T4F, PAT_BALL, 1, 1);
    /* The column of items has a black ground. */
    for (n = 0; n != 10; ++n) {
        if (n != 9) {
            figure_get(PIC_ICONS_T03 + n, &f);
            figure_pack(&f, buffer, 1, 1);
            item_colours[n] = f.colours;
        } else {
            memset(buffer, CLEAR4 * 0x11, 128);
        }
        for (slot = 0; slot != 128; ++slot) {
            if ((buffer[slot] & 0x0F) == CLEAR4)
                buffer[slot] &= 0xF0;
            if ((buffer[slot] & 0xF0) == CLEAR4 << 4)
                buffer[slot] &= 0x0F;
        }
        patterns_from(buffer, PAT_ITEMS + n, 128);
    }
}

/* The first picture of each level's tiles, things and bodies. */
static const uint16_t pic_tiles[4] = { PIC_LEVEL1_T01, PIC_LEVEL2_T01, PIC_LEVEL3_T01, PIC_LEVEL4_T01 };
static const uint16_t pic_things[4] = { PIC_THINGS1_K0, PIC_THINGS2_K0, PIC_THINGS3_K0, PIC_THINGS4_K0 };
static const uint16_t pic_bodies[4] = { PIC_BODIES1_B1, PIC_BODIES2_B1, PIC_BODIES3_B1, PIC_BODIES4_B1 };
static const uint8_t body_kinds[5] = { 1, 3, 5, 7, 8 };

#define HIT_TABLE 0x7303        /* the original's: bit 7 is a tile in front of the skater */

void world_level(void)
{
    uint8_t n, hit[0x50];
    uint16_t i;
    figure_t f;
    uint8_t *p;

    orig_copy(hit, HIT_TABLE, sizeof hit);
    for (n = 1; n != 0x50; ++n) {
        figure_get(pic_tiles[level] + n - 1, &f);
        tile_page[n] = f.page;
        tile_at[n] = f.at;
        if (!(hit[n] & 0x80))
            continue;
        p = AT(WIN_FROM + f.at);
        for (i = 256; i; --i, ++p)
            if (*p != PIC_TRANSPARENT)
                *p |= 0x80;
    }
    for (n = 0; n != THING_KINDS; ++n) {
        thing_colours[n] = figure_up(pic_things[level] + n, PAT_THINGS + n, 1, 1);
        memcpy(thing_pattern[n], buffer, 128);
    }
    for (n = 0; n != 5; ++n) {
        body_first[body_kinds[n]] = PAT_BODIES + (n << 2);
        body_colours[body_kinds[n]] = figure_up(pic_bodies[level] + n, PAT_BODIES + (n << 2), 2, 2);
    }
}

/* --- the ring of tiles -----------------------------------------------------*/

static uint8_t drawn[16][VIEW_ROWS];

static void column_draw(uint16_t column, const uint8_t *code)
{
    uint8_t s = (uint8_t)column & 0x0F, r, y, c;
    uint8_t *have = drawn[s], *to;

    for (r = 0; r != VIEW_ROWS; ++r, ++have, ++code) {
        c = *code;
        if (c == *have)
            continue;
        *have = c;
        y = PLAY_TOP + ((6 - r) << 4);
        ZXN_WRITE_MMU0(PAGE_L2 + (y >> 5));
        to = AT(WIN_TO + ((uint16_t)(y & 0x1F) << 8) + (s << 4));
        if (!c) {
            tile16_clear(to);
            continue;
        }
        ZXN_WRITE_MMU1(tile_page[c]);
        tile16(to, AT(WIN_FROM + tile_at[c]));
    }
}

static const shot_t *was, *is;

void world_life(void)
{
    uint8_t c;

    ZXN_WRITE_REG(0x1C, 0x01);
    ZXN_WRITE_REG(0x18, 0);
    ZXN_WRITE_REG(0x18, (uint8_t)(PLAY_WIDE - 1));
    ZXN_WRITE_REG(0x18, PLAY_TOP);
    ZXN_WRITE_REG(0x18, PLAY_TOP + 111);
    palette_front();
    is = shots + shot_now;
    was = is;
    memset(drawn, 0xFF, sizeof drawn);
    for (c = 0; c != 16; ++c)
        column_draw((is->half >> 1) + c, is->tile[c]);
}

void world_pass(void)
{
    uint8_t c;
    uint16_t first;

    is = shots + shot_now;
    was = shots + (shot_now ^ 1);
    /* What changed in the last pass shows now, at the end of the way to it. */
    first = was->half >> 1;
    for (c = 0; c != 15; ++c)
        column_draw(first + c, was->tile[c]);
    if (is->half < was->half) {
        for (c = 0; c != 15; ++c)
            column_draw((is->half >> 1) + c, is->tile[c]);
        return;
    }
    for (c = 0; c != 15; ++c)
        if ((is->half >> 1) + c >= first + 15)
            column_draw((is->half >> 1) + c, is->tile[c]);
}

/* --- one picture -----------------------------------------------------------*/

static uint8_t to_go;           /* 64 less the part of the way */
static uint8_t next_sprite, last_sprite = SPR_WORLD;
static uint8_t scroll_x;
static uint16_t slow_x;         /* of the backdrop, 0 to 319 */

static struct { uint8_t kind, rows; } cuts[10];
static uint8_t cut_count;

static uint8_t skater_now, skater_new;  /* the slot that pattern RAM has, and is to have */
static uint8_t skater_noise;

/* Between two places. A long way is a jump. */
static uint8_t between(uint8_t from, uint8_t to)
{
    uint8_t d;

    if (from == to)
        return to;
    if ((int8_t)(to - from) > 0) {
        d = to - from;
        if (d > 40)
            return to;
        return to - (uint8_t)(((uint16_t)d * to_go) >> 6);
    }
    d = from - to;
    if (d > 40)
        return to;
    return to + (uint8_t)(((uint16_t)d * to_go) >> 6);
}

/* x of a thing or a body on the display: from 0xE8 it is left of the play area. */
static uint16_t across(uint8_t x)
{
    return x >= 0xE8 ? (uint16_t)x - 224 : (uint16_t)x + 32;
}

static void put(uint8_t x, uint8_t y, uint8_t pattern, uint8_t flags)
{
    if (next_sprite != 128)
        sprite_put(next_sprite++, across(x), y, pattern, flags);
}

static void put_coins(void)
{
    uint8_t n, x, y;
    const view_coin_t *c = is->coin, *o = was->coin;

    for (n = 10; n; --n, ++c, ++o) {
        if (!c->value)
            continue;
        x = c->x;
        y = c->y;
        if (o->value == c->value) {
            x = between(o->x, x);
            y = between(o->y, y);
        }
        y = 159 - y;
        put(x, y, PAT_COINS - 2 + (c->value << 1), coin_colours[c->value]);
        put(x + 16, y, PAT_COINS - 1 + (c->value << 1), coin_colours[c->value]);
    }
}

static void put_skater(void)
{
    uint8_t slot, w, h, y, r, c, flags;
    int16_t x, at;

    slot = frame_slot[is->frame];
    skater_new = slot;
    skater_noise = is->appear >= 2 ? is->appear : 0;
    if (!slot || is->y > 111)
        return;
    w = frame_wide[is->frame];
    h = frame_high[is->frame];
    y = between(was->y, is->y);
    x = between(was->x, is->x);
    /* The picture of a skater that goes left is a mirror picture. */
    if (is->left)
        x = x - is->dx + 14 - (w - 1);
    else
        x = x + is->dx - 14;
    x += 32;
    y = 159 - y - (h - 1);
    flags = skater_colours | (is->left ? FLIP : 0);
    for (r = 0; r < h; r += 16) {
        for (c = 0; c != 3; ++c) {
            if ((c << 4) >= w)
                break;
            at = is->left ? x + w - 16 - (c << 4) : x + (c << 4);
            if (at < 0 || next_sprite == 128)
                continue;
            sprite_put(next_sprite++, at, y + r, PAT_SKATER + (r ? 3 : 0) + c, flags);
        }
    }
}

static void put_bodies(void)
{
    uint8_t n = 20, x, y, p, f;
    const view_body_t *b = is->body + 20, *o = was->body + 20;

    while (n) {
        --n;
        --b;
        --o;
        if (!b->kind)
            continue;
        x = b->x;
        y = b->y;
        if (o->kind && o->flags == b->flags) {
            x = between(o->x, x);
            y = between(o->y, y);
        }
        if (b->flags == BODY_GROUND) {
            p = body_first[b->kind];
            f = body_colours[b->kind];
            y = 159 - 23 - y;
            put(x, y, p, f);
            put(x + 16, y, p + 1, f);
            put(x, y + 16, p + 2, f);
            put(x + 16, y + 16, p + 3, f);
            continue;
        }
        y = 159 - 15 - y;
        if (!b->flags)
            put(x, y, b->kind < 0x1B ? PAT_SMOKE : b->kind < 0x1D ? PAT_SMOKE + 1 : PAT_SMOKE + 2, smoke_colours);
        else if (b->flags == BODY_BALL)
            put(x, y, PAT_BALL, ball_colours);
        else
            put(x, y, PAT_CAN, can_colours);
    }
}

static void put_things(void)
{
    uint8_t n, m, x, y, top, rows;
    const view_thing_t *t = is->thing, *o;

    cut_count = 0;
    for (n = is->things; n; --n, ++t) {
        x = t->x;
        y = t->y;
        o = was->thing;
        for (m = was->things; m; --m, ++o)
            if (o->n == t->n && o->column == t->column) {
                x = between(o->x, x);
                top = o->y - y + 8;
                if (top < 17)
                    y = between(o->y, y);
                break;
            }
        if (m == 0)
            x += is->half != was->half ? to_go >> 3 : 0;
        top = y + 15;
        if (t->cut) {
            rows = top - ((t->y + 15) & 0xF0) + 1;
            if (rows & 0x80 || !rows)
                continue;
            if (rows < 16) {
                if (cut_count == 10)
                    continue;
                cuts[cut_count].kind = t->kind;
                cuts[cut_count].rows = rows;
                put(x, 159 - top, PAT_CUT + cut_count, thing_colours[t->kind]);
                ++cut_count;
                continue;
            }
        }
        put(x, 159 - top, PAT_THINGS + t->kind, thing_colours[t->kind]);
    }
}

/* The skater comes up out of the ground in a cloud of dots, and gets whole from
 * the head down. */
static void skater_dots(uint8_t *p, uint8_t appear)
{
    static uint8_t seed;
    uint8_t r, c, *q;
    uint8_t shown = appear < 8 ? appear << 2 : 32;
    uint8_t whole = appear >= 16 ? ((appear - 16) << 1) + 1 : 0;

    for (r = whole; r < 32; ++r) {
        q = p + (r & 0x10 ? 384 : 0) + ((r & 0x0F) << 3);
        for (c = 3; c; --c, q += 128)
            if (r < shown)
                dots8(q, seed += 59);
            else
                memset(q, CLEAR4 * 0x11, 8);
    }
}

void world_make(uint8_t n)
{
    uint16_t left;
    uint8_t s;

    to_go = 64 - n;
    left = is->half << 3;
    if (is->half > was->half)
        left -= (uint8_t)(is->half - was->half) * to_go >> 3;
    else if (is->half < was->half)
        left += (uint8_t)(was->half - is->half) * to_go >> 3;
    scroll_x = (uint8_t)left;
    slow_x = (left >> 2) % 320;

    next_sprite = SPR_WORLD;
    put_coins();
    if (is->frame != 0xFF)
        put_skater();
    put_bodies();
    put_things();
    s = next_sprite;
    while (next_sprite < last_sprite)
        attributes[(uint16_t)next_sprite++ * 5 + 3] = 0x40;
    last_sprite = s;
    if (skater_new && skater_noise) {
        ZXN_WRITE_MMU0(skater_page(skater_new));
        memcpy(buffer, WIN_TO + skater_at(skater_new), 768);
        skater_dots(buffer, skater_noise);
    }
}

void world_nothing(uint8_t all)
{
    uint8_t n;

    for (n = all ? 0 : SPR_WORLD; n != 128; ++n)
        attributes[(uint16_t)n * 5 + 3] = 0x40;
    last_sprite = SPR_WORLD;
    cut_count = 0;
    skater_new = 0;
    attributes_out();
}

void world_figure(void)
{
    is = shots + shot_now;
    was = is;
    world_make(64);
}

void world_show(void)
{
    uint8_t n;
    uint16_t move[2];

    ZXN_WRITE_REG(0x16, scroll_x);
    attributes_out();
    move[0] = SP_COPPER_MOVE(0x2F, slow_x >> 8);
    move[1] = SP_COPPER_MOVE(0x30, (uint8_t)slow_x);
    sp_copper_load(1, move, 2);
    if (skater_new && (skater_noise || skater_new != skater_now)) {
        ZXN_WRITE_MMU0(skater_page(skater_new));
        if (skater_noise) {
            patterns_from(buffer, PAT_SKATER, 768);
            skater_now = 0;
        } else {
            patterns_from(WIN_TO + skater_at(skater_new), PAT_SKATER, 768);
            skater_now = skater_new;
        }
    }
    for (n = 0; n != cut_count; ++n) {
        patterns_from(thing_pattern[cuts[n].kind], PAT_CUT + n, (uint16_t)cuts[n].rows << 3);
        pattern_fill(128 - (cuts[n].rows << 3));
    }
}

/* --- the column of items ---------------------------------------------------*/

void items_draw(void)
{
    uint8_t n, y, m;

    for (n = 0; n != 7; ++n) {
        y = 48 + (n << 4);
        sprite_put(SPR_ITEMS + n, 232 + 32, y, PAT_ITEMS + n, item_colours[n]);
        m = panel.got[n] == TILE_CROSS ? 7 : 8;
        sprite_put(SPR_ITEMS + 7 + n, 248 + 32, y, PAT_ITEMS + m, item_colours[m]);
        sprite_put(SPR_ITEMS + 14 + n, 224 + 32, y, PAT_ITEMS + 9, 0);
    }
}
