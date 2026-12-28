/* The course: its columns, the things that stand in it, the bodies that move
 * over it, and what is at a pixel. */
#include <string.h>
#include "inside.h"

thing_t things[THINGS];
body_t bodies[BODIES];
coin_t coins[COINS];

uint8_t tile_hit[0xAD], thing_start[THINGS];
uint8_t arc_steps[13], spawns[20];

uint8_t touched, hit_mask, hit_code, probe_x, probe_y, column_high, map_lost, push_backs;
uint8_t *hit_cell;

seen_t seen[SEEN];
uint8_t seen_count;

static uint8_t serial;          /* of a fall: the parts of a beam have the same */

static uint8_t stacked[16];
/* The bodies that are in the original's picture when the skater looks. A body
 * that a can hits is still there in that pass. */
static body_t drawn[BODIES];
static uint8_t drawn_count;
static uint8_t half;            /* 8: the first column shows its right half only */

/* --- what is at a pixel ----------------------------------------------------*/

void look_at_probe(void)
{
    uint8_t y = probe_y | 7;
    uint8_t *c = cells + CELL_EDGE + (probe_x >> 3);
    uint8_t code;

    if (y < 0x6F)
        c += (uint16_t)(uint8_t)(0x6F - y) << 2;
    hit_cell = c;
    code = *c;
    hit_code = code;
    if (code >= HIT_BODY) {
        touched = code;
        return;
    }
    if (code >= TILE_THING) {
        /* The original looks at the cell 5 to the right for a body here. */
        if (c[5] & 0x80) {
            touched = HIT_PASS;
        } else {
            hit_mask = things[code - TILE_THING].kind & 0x7F;
            touched = tile_hit[0x54 + hit_mask] & 0x7F;
        }
        return;
    }
    hit_mask = code;
    touched = tile_hit[code] & 0x7F;
}

/* The 8 pixels in a row at the probe. All things and bodies are at a multiple of
 * 8 pixels. */
static uint8_t eight(void)
{
    uint8_t x = (probe_x & 0xF8) + half, c = x >> 4, n = stacked[c], v = 0, r, b, i;
    const stack_t *s = stack[c];
    const body_t *o;
    const uint8_t *p;

    if (probe_y > 0x6F)
        return 0;
    while (n) {
        n--;
        r = s[n].top - probe_y;
        if (r < s[n].rows) {
            p = s[n].bits + (uint8_t)(r << 1);
            v = x & 8 ? p[1] : p[0];
            break;
        }
    }
    for (i = drawn_count, o = drawn; i; i--, o++) {
        x = (probe_x & 0xF8) - o->x;
        if (o->flags == BODY_GROUND) {
            r = o->y + 23 - probe_y;
            if (x >= 24 || r >= 24)
                continue;
            b = r + (r << 1) + (x >> 3);
            /* The picture after this one is its mask. */
            v = (v & ~body_bits[o->kind + 1][b]) ^ body_bits[o->kind][b];
        } else {
            r = o->y + 15 - probe_y;
            if (x >= 16 || r >= 16)
                continue;
            b = (r << 1) + (x >> 3);
            v = (v & ~tile_bits[o->kind + 1][b]) ^ tile_bits[o->kind][b];
        }
    }
    return v;
}

uint8_t ground_here(void)
{
    return eight() & hit_mask;
}

/* --- the map ---------------------------------------------------------------*/

uint8_t *map_step(uint8_t *at)
{
    at++;
    if (*at == MAP_HEIGHT) {
        column_high = at[1] & 0x0F;
        at += 4;
    }
    return at;
}

uint8_t *map_next(uint8_t *at)
{
    at += column_high + 1;
    if (*at == MAP_END)
        return 0;
    if (*at == MAP_HEIGHT) {
        column_high = at[1] & 0x0F;
        at += 4;
    }
    return at;
}

#define MAP_FIRST 4             /* after the first header */
#define map_place() (map + MAP_FIRST + (me.place >> 1))

uint8_t *map_at_probe(void)
{
    uint8_t *at = map_place(), *next;
    uint8_t n = probe_x, code = hit_code;

    map_lost = 0;
    column_high = me.height;
    if (me.place & 1)
        n += 8;
    for (n >>= 4; n; n--) {
        next = map_next(at);
        if (next)
            at = next;
    }
    at += probe_y >> 4;
    if (*at == code)
        return at;
    if (at[1] == MAP_END)
        map_lost = 1;
    return 0;
}

void course_scroll(void)
{
    uint8_t *at;

    if (!scrolling)
        return;
    push_backs = 0;
    skate_x -= 0x0800;
    if ((uint8_t)(skate_x >> 8) < 0x40) {
        scrolling = 0;
        return;
    }
    pass_did |= DID_SCROLL;
    ++me.half;
    if (me.place & 1) {
        column_high = me.height;
        at = map_next(map_place());
        if (at) {
            me.height = column_high;
            me.place = (uint16_t)(at - map - MAP_FIRST) << 1;
        } else {
            me.place &= ~1;
            --me.half;
        }
    } else {
        me.place++;
    }
    if (++me.scrolled >= 10) {
        me.scrolled = 0;
        points(0);
    }
}

/* --- things ----------------------------------------------------------------*/

/* The two animation bytes that all copies of one thing in a pass go through, one
 * after the other. */
static struct { uint8_t kind, anim; } wave[15];
static uint8_t thing_kind;

static void animate(uint8_t *kind, uint8_t *anim)
{
    const uint8_t *seq = tile_hit + 0x65 + ((*anim >> 4) - 1) * 2;
    uint8_t n = (*anim & 0x0F) + 1;

    seq = tile_hit + (uint16_t)(seq[0] | (uint16_t)seq[1] << 8) - 0x7303;
    if (n >= *seq)
        n = 0;
    thing_kind += seq[1 + n];
    *kind = (*kind & 0x80) | thing_kind;
    *anim = (*anim & 0xF0) | n;
}

static void thing_moves(thing_t *t, uint8_t n)
{
    uint8_t y = t->y & 0x7F, step = t->move & 7, count = (t->count & 0x0F) + 1;

    if (t->move & 8)
        y = y >= step ? y - step : 0;
    else if ((y += step) >= 0x6F)
        y = 0x6F;
    if (count >= t->count >> 4) {
        if (t->flags & 2) {
            t->move ^= 8;
            return;
        }
        if ((t->move & 0x30) == 0x30)
            t->move ^= 8;
        else
            y = thing_start[n] & 0x7F;
        count = 0;
    }
    t->count = (t->count & 0xF0) | count;
    t->y = (t->y & 0x80) | y;
}

/* The ball of the workman. */
static void thing_throws(uint8_t x, uint8_t y)
{
    body_t *b = body_free(0);

    if (!b)
        return;
    b->kind = TILE_BALL;
    b->x = x;
    b->y = y - 12;
    b->frame = 0x80;
    b->flags = BODY_BALL;
    b->fall = 0;
}

static void mark(uint8_t *c, uint8_t code, uint8_t left, uint8_t right, uint8_t tall)
{
    if (left) {
        c[0] = code;
        c[CELLS_WIDE] = code;
        if (tall)
            c[2 * CELLS_WIDE] = code;
    }
    if (right) {
        c += left;
        c[0] = code;
        c[CELLS_WIDE] = code;
        if (tall)
            c[2 * CELLS_WIDE] = code;
    }
}

static uint8_t *cell_at(uint8_t x, uint8_t y)
{
    uint8_t *c = cells + CELL_EDGE + (x >> 3);

    y |= 7;
    if (y < 0x6F)
        c += (uint16_t)(uint8_t)(0x6F - y) << 2;
    return c;
}

/* The things and tiles of the columns in view, from the left: they move, and
 * then they are in `cells` and `stack`. */
void course_things(void)
{
    uint8_t *at = map_place();
    uint8_t c, r, code, x = 0, y, n, last = 14, left, right, old;
    stack_t *s;
    thing_t *t;

    memset(cells + CELL_EDGE, 0, CELLS);
    memset(wave, 0, sizeof wave);
    memset(stacked, 0, sizeof stacked);
    seen_count = 0;
    half = me.place & 1 ? 8 : 0;
    column_high = me.height;
    if (half)
        last = 15;
    for (c = 0; c != last; c++) {
        left = !half || c != 0;
        right = !half || c != 14;
        s = stack[c];
        n = 0;
        y = 0x0F;
        for (r = column_high + 1; r; r--, y += 16, at++) {
            code = *at;
            if (!code)
                continue;
            if (code >= 0x80 + TILE_THING) {
                /* Something starts to fall while this is the first column. */
                if (x == 0) {
                    me.spawn = code - (0x80 + TILE_THING);
                    if (!me.spawn_state) {
                        me.spawn_wait = 0;
                        me.spawn_state = 1;
                    }
                }
                continue;
            }
            if (code & 0x80)
                continue;       /* somebody has it */
            if (code < TILE_THING) {
                if (code == 0x23)
                    *at = 0x25;
                else if (code == 0x25)
                    *at = 0x24;
                mark(cell_at(x, y), code, left, right, 0);
                if (tile_hit[code] & 0x80)
                    continue;   /* in front of the skater: not ground */
                s[n].bits = tile_bits[code];
                s[n].top = y;
                s[n].rows = 16;
                n++;
                continue;
            }
            t = things + (code - TILE_THING);
            if (!(t->kind & 0x80))
                continue;
            thing_kind = old = t->kind & 0x7F;
            if (t->anim) {
                if (old >= 2 && old < 5) {
                    uint8_t w = code - TILE_THING;
                    if (wave[w].kind) {
                        thing_kind = wave[w].kind & 0x7F;
                        animate(&wave[w].kind, &wave[w].anim);
                    } else {
                        animate(&t->kind, &t->anim);
                        wave[w].kind = t->kind;
                        wave[w].anim = t->anim;
                    }
                } else {
                    animate(&t->kind, &t->anim);
                }
            }
            if (t->move)
                thing_moves(t, code - TILE_THING);
            if (thing_kind != old && thing_kind == 0x0C)
                thing_throws(x, t->y & 0x7F);
            mark(cell_at(x, t->y & 0x7F), code, left, right,
                 (t->kind & 0x7F) == 0x0D || (t->kind & 0x7F) == 0x0E);
            if (seen_count != SEEN) {
                seen[seen_count].column = c;
                seen[seen_count].n = code - TILE_THING;
                seen[seen_count].kind = thing_kind;
                seen[seen_count].y = t->y;
                ++seen_count;
            }
            s[n].bits = thing_bits[thing_kind];
            s[n].top = t->y & 0x7F;
            s[n].rows = t->y & 0x80 ? (t->y & 0x0F) + 1 : 16;
            n++;
        }
        stacked[c] = n;
        if (*at == MAP_END)
            break;
        if (*at == MAP_HEIGHT) {
            column_high = at[1] & 0x0F;
            at += 4;
        }
        x += c == 0 && half ? 8 : 16;
    }
}

/* --- bodies ----------------------------------------------------------------*/

body_t *body_free(uint8_t first)
{
    body_t *b = bodies + first;
    uint8_t n;

    for (n = 10; n; n--, b++)
        if (!b->kind)
            return b;
    return 0;
}

static void probe_at(uint8_t x, uint8_t y)
{
    probe_x = x;
    probe_y = y;
    look_at_probe();
}

uint8_t course_spawn(void)
{
    const uint8_t *r;
    uint8_t n = me.spawn, x, dy = 0, kind, count, fall;
    body_t *b = 0;

    if (!n) {
        me.spawn_state = 0;
        return 0;
    }
    if (n >= 6) {
        scrolling = 0;
        if ((uint8_t)(skate_x >> 8) >= 0x78)
            pass_did |= DID_FINISH;
        return 0;
    }
    r = spawns + (uint8_t)((n - 1) << 2);
    memcpy(me.spawn_rec, r, 4);
    if (random8() & r[0]) {
        if (me.spawn_wait--)
            return 0;
        me.spawn_wait = r[1];
        dy = random8() & 0x18;
        x = (uint8_t)(r[3] << 3) - dy;
    } else {
        kind = r[3] << 3;
        do
            x = (random8() & 0x78) + 0x30;
        while (x >= kind);
    }
    serial = (serial + 1) & 0x7F;
    probe_at(x + 0x0C, 0x6F + dy);
    if (touched != HIT_NONE)
        return 1;
    fall = (random8() & 3) + (r[2] >> 4);
    kind = r[2] & 0x0F;
    if (kind == 5 && me.spawn_state != 1)
        return 0;
    me.spawn_state = 2;
    for (count = (r[3] >> 5) + 1; count; count--) {
        b = body_free(0);
        if (!b)
            return 0;
        b->kind = kind;
        b->x = x;
        b->y = 0x6F;
        b->frame = serial;
        b->flags = BODY_GROUND;
        b->fall = fall;
        if (kind == 5)
            kind = 7;
        x += 24;
    }
    if (kind == 7)
        b->kind = 8;
    return 0;
}

/* A beam stops as one. */
static void body_lands(body_t *b)
{
    body_t *o = bodies;
    uint8_t n;

    b->fall = 0;
    if (b->kind < 5 || b->kind >= 9)
        return;
    for (n = 10; n; n--, o++)
        if (o->frame == b->frame) {
            o->y = b->y;
            o->fall = 0;
        }
}

static void body_puffs(body_t *b)
{
    b->kind = 0x1B;             /* the next picture of the smoke */
    b->flags = 0;
    b->x &= 0xF8;
}

/* The way of a ball or a can: 1 when it is gone. */
static uint8_t body_flies(body_t *b)
{
    uint8_t f = (b->frame & 0x7F) + 1, step, x;

    if (f >= 13)
        f = 12;
    b->frame = (b->frame & 0x80) | f;
    step = arc_steps[f];
    x = b->y + step;
    if (step & 0x80 && x >= step)
        return 1;
    b->y = x;
    x = b->x;
    if (b->frame & 0x80) {
        if (x < 8)
            return 1;
        x -= 8;
    } else {
        x += 16;
        if (x >= 0xE0)
            return 1;
    }
    if (scrolling) {
        if (x < 8)
            return 1;
        x -= 8;
    }
    b->x = x;
    probe_at(x + 8, b->y + 8);
    return 0;
}

/* A can hits a body. */
static uint8_t can_hits(void)
{
    body_t *o;

    if (touched == HIT_NONE || touched < HIT_BODY)
        return 0;
    o = bodies + (touched - HIT_BODY);
    if (o->kind < 5 || o->kind >= 9) {
        o->kind = 0x19;
        o->x &= 0xF8;
        coin_new(2, o->x + 8, o->y + 0x18);
        o->flags = 0;
        points(0x80 | 2);
    }
    sound(2);
    return 1;
}

static void body_marks(uint8_t *c, uint8_t n)
{
    n |= HIT_BODY;
    c[0] = n;
    c[1] = n;
    c[CELLS_WIDE] = n;
    c[CELLS_WIDE + 1] = n;
}

void course_bodies(void)
{
    uint8_t n, y, x;
    body_t *b = bodies;

    drawn_count = 0;
    for (n = 0; n != BODIES; n++, b++) {
        if (!b->kind)
            continue;
        if (b->flags == BODY_GROUND) {
            x = b->x;
            y = b->y - b->fall;
            if (b->y < b->fall) {
                body_lands(b);
                y = b->kind;
                if (y >= 5 && y < 9) {
                    /* The original goes on with the first can in its place. */
                    b = bodies + 10;
                    y = bodies[9].frame;
                }
            }
            b->y = y;
            if (scrolling)
                x -= 8;
            if (x >= 0xC0 && x < 0xE8) {
                b->kind = 0;
                b = bodies + n;
                continue;
            }
            b->x = x;
            probe_at(x + 0x0C, b->y);
            if (touched == HIT_NONE)
                b->fall = 4;
            if (touched < HIT_PASS || touched >= HIT_BODY)
                body_lands(b);
            b = bodies + n;
            body_marks(hit_cell - 2 * CELLS_WIDE, n);
            drawn[drawn_count++] = *b;
        } else if (b->flags == BODY_BALL) {
            if (body_flies(b) || touched < HIT_SOLID_END)
                body_puffs(b);
            else {
                body_marks(hit_cell, n);
                drawn[drawn_count++] = *b;
            }
        } else if (b->flags == BODY_CAN) {
            if (body_flies(b) || can_hits() || touched < HIT_SOLID_END) {
                body_puffs(b);
                continue;
            }
            probe_at(b->x + 8, b->y + 16);
            if (can_hits()) {
                body_puffs(b);
                continue;
            }
            probe_at(b->x + 8, b->y);
            if (can_hits())
                body_puffs(b);
            else
                drawn[drawn_count++] = *b;
        } else {
            /* A puff of smoke: 0x19, 0x1B, 0x1D. */
            if (b->kind >= 0x1F)
                b->kind = 0;
            else {
                b->kind += 2;
                b->x &= 0xF8;
            }
        }
    }
}

/* --- coins -----------------------------------------------------------------*/

void coin_new(uint8_t value, uint8_t x, uint8_t y)
{
    uint8_t n;
    coin_t *c = coins;

    for (n = COINS; n; n--, c++)
        if (!c->left) {
            c->left = 31;
            c->value = value;
            c->x = x & 0xF8;
            c->y = y > 0x6F ? 0x6F : y;
            return;
        }
}

void course_coins(void)
{
    uint8_t n;
    coin_t *c = coins;

    for (n = COINS; n; n--, c++) {
        if (!c->left || !--c->left)
            continue;
        if (scrolling) {
            c->x -= 8;
            if (!c->x) {
                c->left = 0;
                continue;
            }
            /* The original loses the low bits of its row here. */
            c->y = 0x6F - ((0x6F - c->y) & 0xF8);
        }
        if (c->left < 0x1A) {
            c->y += 6;
            if (c->y > 0x6F)
                c->left = 0;
        }
    }
}

/* --- the start -------------------------------------------------------------*/

void course_reset(void)
{
    uint8_t n;
    uint8_t *at = map + MAP_FIRST;
    thing_t *t;

    memset(bodies, 0, sizeof bodies);
    memset(coins, 0, sizeof coins);
    while (*at != MAP_END) {
        n = *at & 0x7F;
        if (n < TILE_THING) {
            *at = n;            /* what a skater took is there again */
        } else {
            n -= TILE_THING;
            t = things + n;
            t->kind = t->first | 0x80;
            t->anim &= 0xF0;
            if (t->move) {
                if ((t->move & 0x30) != 0x10)
                    t->move |= 8;
                t->count &= 0xF0;
            }
            t->y = (t->y & 0x80) | thing_start[n];
        }
        at = map_step(at);
    }
}
