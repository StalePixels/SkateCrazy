/* The way into the bank: what the program asks of the rules, and what the view
 * and the panel get after it. */
#include <string.h>
#include <arch/zxn.h>
#include "inside.h"
#include "game/game.h"
#include "mem/mem.h"

player_t players[2];

/* The codes of the tiles in view: 15 columns from the left edge, so one more
 * than is in view, for a picture on the way to the next pass. */
static void take_tiles(shot_t *s)
{
    uint8_t *at = map + 4 + (me.place >> 1), *p;
    uint8_t c, r, code;

    memset(s->tile, 0, sizeof s->tile);
    column_high = me.height;
    for (c = 0; c != 15; ++c) {
        p = s->tile[c];
        for (r = 0; r <= column_high; ++r) {
            code = at[r];
            *p++ = code < TILE_THING ? code : 0;
        }
        at = map_next(at);
        if (!at)
            break;
    }
}

static void take_shot(void)
{
    shot_t *s;
    uint8_t n, x;
    view_thing_t *t;
    body_t *b = bodies;
    coin_t *c = coins;

    shot_now ^= 1;
    s = shots + shot_now;
    s->half = me.half;
    take_tiles(s);
    s->x = (uint8_t)(skate_x >> 8);
    s->y = skate_y;
    s->frame = frame;
    s->dx = frame_dx;
    s->left = facing_left;
    s->appear = appearing;
    s->springs = air && air_kind == AIR_SPRING;
    s->things = seen_count;
    t = s->thing;
    for (n = 0; n != seen_count; ++n, ++t) {
        x = seen[n].column;
        t->column = (me.half >> 1) + x;
        t->n = seen[n].n;
        t->kind = seen[n].kind;
        t->x = x << 4;
        if (me.half & 1)
            t->x -= 8;
        t->y = (seen[n].y & 0x7F) - 15;
        t->cut = seen[n].y & 0x80;
    }
    for (n = 0; n != BODIES; ++n, ++b) {
        s->body[n].kind = b->kind;
        s->body[n].x = b->x;
        s->body[n].y = b->y;
        s->body[n].flags = b->flags;
    }
    for (n = 0; n != COINS; ++n, ++c) {
        s->coin[n].value = c->left ? c->value : 0;
        s->coin[n].x = c->x;
        s->coin[n].y = c->y;
    }
}

static void take_panel(void)
{
    uint8_t n;
    player_t *p;

    players[player] = me;
    for (n = 0; n != 2; ++n) {
        p = players + n;
        memcpy(panel.score[n], p->score, 7);
        panel.lives[n] = p->lives;
        panel.cans[n] = p->cans;
    }
    panel.time[0] = me.minutes;
    panel.time[1] = me.tens;
    panel.time[2] = me.seconds;
    panel.time[3] = me.tenths;
    memcpy(panel.item, me.item, 14);
}

/* The 48K ROM as it is in the Next. */
uint8_t rom_byte(uint16_t at)
{
    uint8_t v;

    ZXN_WRITE_MMU0(0xFF);
    v = *AT(at);
    ZXN_WRITE_MMU0(PAGE_COURSE);
    return v;
}

#define ITEMS   0x8123          /* the original's: the 7 tiles to collect */

/* Both players at the start of the level: 7 half blocks into its map. */
static void level_starts(void)
{
    uint8_t n;

    for (n = 0; n != 2; ++n) {
        memset(&me, 0, sizeof me);
        memcpy(me.score, players[n].score, 7);
        me.lives = 2;
        orig_copy(me.item, ITEMS, 7);
        memset(me.got, TILE_CROSS, 7);
        me.height = map[1] & 0x0F;
        players[n] = me;
    }
    for (n = 7; n; --n) {
        skate_x = 0x8000;
        scrolling = 1;
        course_scroll();
    }
    for (n = 0; n != 2; ++n) {
        players[n].place = me.place;
        players[n].half = me.half;
        players[n].height = me.height;
        players[n].scrolled = 20;
    }
    scrolling = 0;
    skate_y = 0x20;
}

void *rules_entry(void *a)
{
    ask_t *q = a;
    uint8_t n;

    ZXN_WRITE_MMU0(PAGE_COURSE);
    q->end = 0;
    switch (q->what) {
    case R_LOAD:
        rules_load();
        break;
    case R_SCORES:
        memset(players, 0, sizeof players);
        break;
    case R_LEVEL:
        level_starts();
        break;
    case R_START:
        me = players[player];
        panel_right = player ? 0xE8 : 0x30;
        rules_start();
        take_shot();
        shots[shot_now ^ 1] = shots[shot_now];
        take_panel();
        break;
    case R_BEGIN:
        if (air && air_kind == AIR_SPRING)
            spin = 0;
        if (q->b & 0x80)
            spin = 1;
        rules_begin(q->b & 0x1F);
        break;
    case R_END:
        rules_end();
        q->did = pass_did;
        q->end = out_of_time;
        for (n = 0; n != sound_count; ++n)
            sound_play(sounds[n]);
        take_shot();
        take_panel();
        break;
    case R_LOSE:
        q->end = !players[player].lives;
        if (!q->end)
            --players[player].lives;
        me = players[player];
        take_panel();
        break;
    case R_BONUS:
        me = players[player];
        score_bonus();
        take_panel();
        break;
    }
    return 0;
}
