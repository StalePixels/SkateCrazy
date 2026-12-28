/* The skater: the stick, the ways through the air, the ground, and what a touch
 * does. */
#include <string.h>
#include "inside.h"

uint16_t skate_x;
uint8_t skate_y, speed, going_left, facing_left, air, air_kind, hop, ducking, throwing;
uint8_t appearing, going_back, grounded, scrolling, spin, frame, spin_step, skate_step;
int8_t frame_dx;

uint8_t air_sizes[7], air_steps[7][28];
uint8_t hop_steps[9], drop_steps[4], walks[70], spins[4];

static uint8_t hop_key;         /* 1: the hop began. 2: hop again on the ground */
static uint8_t fire_held;
static uint8_t pushing;         /* the stick is to the way of the skate */
static uint8_t drop;            /* how long the skater drops */
static uint8_t head_room;       /* what is above a skater that ducks */
static uint8_t slope, slope_up; /* height between the skates, and 1 when up to the right */
static uint8_t foot_left, foot_right;

/* Where the skater was in each of the last passes. */
static struct {
    uint8_t x, y;
    uint16_t place, half;
    uint8_t height;
} past[PAST];
static uint8_t past_at;
static uint8_t past_facing, past_going;

#define SPEED_MAX   0x3C
#define PX          ((uint8_t)(skate_x >> 8))

static void set_px(uint8_t x)
{
    skate_x = (skate_x & 0xFF) | (uint16_t)x << 8;
}

/* --- through the air -------------------------------------------------------*/

static void air_starts(uint8_t kind)
{
    air_kind = kind;
    air = 1;
    spin = 0;
    spin_step = 0;
    grounded = 0;
    hop = 0;
    drop = 0;
}

static void air_ends(void)
{
    air = 0;
    air_kind = 0;
    spin = 0;
}

/* The end of a life, by a way through the air. */
static void crash(uint8_t kind)
{
    if (hit_cell[-1] == touched)
        set_px(PX - 8);
    if (hit_cell[-2] == touched)
        set_px(PX - 8);
    set_px((PX & 0xF8) + 8);
    speed = 0;
    scrolling = 0;
    appearing = 1;
    air_starts(kind);
}

static void rise(uint8_t step)
{
    uint8_t y = skate_y + step;

    if (step & 0x80) {
        if (y >= step)
            y = 0;
    } else if (y < step) {
        y = 0xFF;
    }
    skate_y = y;
}

static void sink(uint8_t step)
{
    skate_y = skate_y >= step ? skate_y - step : 0;
}

static uint8_t is_floor(uint8_t h)
{
    return h == 0 || h == 3 || h == HIT_PASS;
}

static void air_moves(void)
{
    uint8_t size = air_sizes[air_kind], n;

    n = ++air;
    rise(air_steps[air_kind][(n > size ? size + 1 : n) - 2]);
    if (n < size >> 1)
        return;
    if (air_kind == AIR_SINK || air_kind == AIR_SHOCK || air_kind == AIR_FALL) {
        if (n > size)
            pass_did |= DID_DIE;
        return;
    }
    if (!grounded)
        return;
    if (is_floor(foot_right) && is_floor(foot_left)) {
        speed = 0;
        air_ends();
        return;
    }
    /* Not a floor: over it, head over heels. */
    air = size + 1;
    facing_left = 0;
    going_left = 0;
    spin = 1;
    speed = 0x1F;
    air_kind = AIR_TRIP;
}

/* --- back after a crash ----------------------------------------------------*/

static void go_back(void)
{
    if (++going_back >= PAST) {
        going_back = 0;
        crash(AIR_SHOCK);
        return;
    }
    if (past_at)
        past_at--;
    else
        past_at = PAST - 1;
    set_px(past[past_at].x);
    skate_y = past[past_at].y;
    me.place = past[past_at].place;
    me.half = past[past_at].half;
    me.height = past[past_at].height;
    facing_left = past_facing;
    going_left = past_going;
}

void skater_remembers(void)
{
    if (going_back)
        return;
    past[past_at].x = PX;
    past[past_at].y = skate_y;
    past[past_at].place = me.place;
    past[past_at].half = me.half;
    past[past_at].height = me.height;
    if (++past_at == PAST)
        past_at = 0;
    past_facing = facing_left;
    past_going = going_left;
}

/* Against a wall, or with the head. */
static void bump(void)
{
    if (going_back)
        return;
    going_back = 1;
    air = 0;
    if (speed >= 0x20) {
        air = 1;
        air_kind = AIR_DROP;
        appearing = 0;
    }
    scrolling = 0;
    speed = 0;
    hop = 0;
    spin = 0;
    go_back();
}

/* --- the stick -------------------------------------------------------------*/

static void faster(uint8_t by)
{
    uint8_t s = speed + by;

    if (s < SPEED_MAX)
        speed = s;
}

/* Slower. From a stop the skate goes the other way, with `then` at once. */
static void turn(uint8_t by, uint8_t left, uint8_t then)
{
    if (speed >= by) {
        speed -= by;
        return;
    }
    speed = then;
    going_left = left;
}

static void push(void)
{
    if (going_left == facing_left) {
        speed += 7;
        if (speed >= SPEED_MAX)
            speed = SPEED_MAX;
    } else {
        turn(12, facing_left, 7);
    }
}

static void look(uint8_t left)
{
    air_ends();
    pushing = 1;
    if (facing_left == left || !grounded)
        return;
    speed = 0;
    going_left = left;
    facing_left = left;
}

static void hop_wanted(void)
{
    if (grounded && !hop) {
        hop_key = 1;
        hop = 1;
    }
}

static void hop_stick(uint8_t up)
{
    if (hop_key == 2) {
        hop_wanted();
        return;
    }
    if (!up) {
        hop_key = 0;
        return;
    }
    air_ends();
    if (hop_key == 1)
        return;
    if (grounded)
        hop_wanted();
    else if (hop >= 4)
        hop_key = 2;
}

static void throw_can(void)
{
    body_t *b;
    uint8_t x;

    if (!me.cans)
        return;
    b = body_free(10);
    if (!b)
        return;
    sound(5);
    x = PX - 8;
    if (facing_left)
        x -= 8;
    b->kind = TILE_CAN;
    b->x = x & 0xF8;
    b->y = skate_y + (ducking ? 8 : 16);
    b->frame = facing_left ? 0x80 : 0;
    b->flags = BODY_CAN;
    b->fall = 0;
    me.cans--;
    pass_did |= DID_CANS;
}

static void skate(void)
{
    uint16_t x, step = (uint16_t)speed << 5;

    if (!speed)
        return;
    if (going_left) {
        x = skate_x - step - 0x80;
        if (x < 0x1000)
            return;
    } else {
        x = skate_x + step + 0x80;
        if (x >= 0x8000) {
            scrolling = 1;
            return;
        }
    }
    skate_x = x;
}

void skater_stick(uint8_t stick)
{
    if (going_back) {
        go_back();
        return;
    }
    if (air) {
        if (appearing >= 2) {
            appearing += 2;
            if (appearing == 0x1A) {
                appearing = 0;
                air = 0;
            } else {
                skate_step = 2;
            }
            return;
        }
        hop_key = 0;
        fire_held = 0;
        skate();
        air_moves();
        return;
    }
    pushing = 0;
    if (!ducking) {
        if (stick & STICK_RIGHT)
            look(0);
        if (stick & STICK_LEFT)
            look(1);
    }
    hop_stick(stick & STICK_UP);
    if (stick & STICK_DOWN) {
        ducking = 1;
    } else if (ducking) {
        if (head_room < HIT_SOLID_END) {
            sound(6);
            crash(AIR_SHOCK);
            return;
        }
        ducking = 0;
    }
    throwing = 0;
    if (stick & STICK_FIRE) {
        if (++fire_held == 1) {
            throwing = 1;
            throw_can();
        }
    } else {
        fire_held = 0;
    }
    if (hop) {
        uint8_t n = hop + 1;
        if (n < 8)
            hop = n;
        else
            n = 8;
        rise(hop_steps[n]);
    }
    if (pushing)
        push();
    skate();
}

/* --- what a touch does -----------------------------------------------------*/

static uint8_t takes(uint8_t value)
{
    uint8_t *at, n;

    at = map_at_probe();
    if (!at && map_lost)
        return 0;
    if (at) {
        *at |= 0x80;
        if (hit_code == TILE_CAN) {
            me.cans += 10;
            if (me.cans >= 50)
                me.cans = 50;
            pass_did |= DID_CANS;
        } else {
            for (n = 0; n != 7; n++)
                if (me.item[n] == hit_code) {
                    me.got[n] = TILE_TICK;
                    break;
                }
            pass_did |= DID_ITEM;
        }
    }
    sound(value == 2 ? 4 : 3);
    points(value);
    return 1;
}

/* 1: nothing more of the skater in this pass. */
static uint8_t touch(void)
{
    uint8_t *at;

    if (touched == HIT_NONE)
        return 0;
    if (touched >= HIT_BODY) {
        body_t *b = bodies + (touched - HIT_BODY);
        if (b->kind == TILE_BALL) {
            if (going_left || ++push_backs < 10) {
                speed = SPEED_MAX;
                scrolling = 0;
                going_left = 1;
                return 0;
            }
        } else if (!b->fall) {
            return 0;
        }
        sound(6);
        crash(AIR_SHOCK);
        return 1;
    }
    if (appearing)
        return 0;
    switch (touched) {
    case 0x01:                  /* trips */
        if (air)
            return 0;
        sound(6);
        air_starts(AIR_TRIP);
        return 1;
    case 0x02:                  /* sinks, with both skates in it */
    case 0x22:
        if (foot_left != touched)
            return 0;
        sound(6);
        crash(AIR_SINK);
        return 1;
    case 0x03:                  /* a bush */
        if (speed < 8)
            return 0;
        speed = 8;
        touched = 0;
        sound(2);
        return 0;
    case 0x04:                  /* a spring */
        if (air_kind != AIR_SPRING && air)
            return 0;
        at = map_at_probe();
        if (!at && !map_lost)
            return 1;
        if (at)
            *at = 0x23;
        if (speed < 8)
            speed = 8;
        sound(5);
        air_starts(AIR_SPRING);
        hop_key = 1;
        return 1;
    case 0x09:                  /* the end of a seesaw that is up: both ends change */
        if (hit_code == 0x35)
            return 0;
        at = map_at_probe();
        if (at) {
            *at = 0x35;
            at[column_high + 1] = 0x36;
            *hit_cell = 0x35;
        }
        return 0;
    case 0x0A:
        if (hit_code == 0x34)
            return 0;
        at = map_at_probe();
        if (at) {
            *at = 0x34;
            at[-(int8_t)(column_high + 1)] = 0x33;
            hit_code = 0x34;
            *hit_cell = 0x34;
        }
        return 0;
    case 0x0C:
        if (speed >= 0x18)
            air = 1;
        return 0;
    case 0x10:                  /* things to take, for a skater that ducks */
    case 0x11:
        if (!ducking)
            return 0;
        return takes(touched == 0x10 ? 2 : 3);
    case 0x12:                  /* a balloon */
        things[hit_code - TILE_THING].kind &= 0x7F;
        sound(7);
        points(4);
        return 0;
    case 0x23:                  /* a fountain */
        appearing = 1;
        sound(6);
        air_starts(AIR_FALL);
        return 0;
    }
    return 0;
}

/* --- the ground ------------------------------------------------------------*/

static void probe_foot(int8_t dx)
{
    probe_x = PX + dx;
    probe_y = skate_y + 1;
    look_at_probe();
}

/* 1 when one of the 4 pixels up from the probe is solid. */
static uint8_t head_hits(void)
{
    uint8_t n = 4, solid;

    for (;;) {
        look_at_probe();
        solid = touched < HIT_SOLID_END;
        do {
            if (solid && ground_here())
                return 1;
            if (!--n)
                return 0;
            probe_y++;
        } while (probe_y & 0x0F);
    }
}

/* How high the ground is under a skate: 32 less the pixels down to it. */
static uint8_t height_under(int8_t dx)
{
    uint8_t n = 32, left, solid, blocks = 3;

    probe_x = PX + dx;
    probe_y = skate_y + 16;
    if (probe_y >= 0x70)
        probe_y = 0x6F;
    left = probe_y + 1;
    do {
        look_at_probe();
        solid = touched < HIT_SOLID_END;
        do {
            if (!--left)
                return n;
            if (solid && ground_here())
                return n;
            if (!--n)
                return 0;
            probe_y--;
        } while ((probe_y & 0x0F) != 0x0F);
    } while (--blocks);
    return n;
}

static void rolls(void)
{
    uint8_t by;

    if (slope >= 3) {
        by = (slope >> 2) + 9;
        if (slope_up == going_left)
            faster(by);
        else
            turn(by, slope_up, by);
    }
    if (speed)
        speed--;
}

static void stands(void)
{
    if (going_back) {
        going_back = 0;
        air = 0;
        air_kind = 0;
    }
    grounded = 1;
    if (air)
        return;
    hop = 0;
    drop = 0;
    spin_step = 0;
    rolls();
}

/* A touch at the very end of the original's work: what it stops is more. */
static uint8_t last_touch(void)
{
    stands();
    return touch() ? 2 : 0;
}

uint8_t skater_lands(void)
{
    uint8_t l, r, y;

    foot_left = foot_right = 0;
    head_room = HIT_NONE;

    probe_x = PX;
    probe_y = skate_y + 7;
    look_at_probe();
    if (touch())
        return 1;
    probe_y = skate_y + 0x1D;   /* probe_x is no longer the skater's after a score */
    look_at_probe();
    head_room = touched;
    probe_y = skate_y + (ducking ? 0x0D : 0x1D);
    look_at_probe();
    if (touch())
        return 1;

    grounded = 0;
    y = skate_y + (ducking ? 8 : 0x18);
    probe_y = y < 0x6C ? y : 0x6B;
    probe_x = PX - 3;
    if (head_hits()) {
        bump();
        return 0;
    }
    probe_x = PX + 3;
    if (head_hits()) {
        bump();
        return 0;
    }

    probe_foot(-3);
    if (touch())
        return 1;
    foot_left = touched;
    probe_foot(3);
    if (touch())
        return 1;
    foot_right = touched;

    l = height_under(-3);
    r = height_under(3);
    if (r >= l) {
        slope = r - l;
        slope_up = 1;
    } else {
        slope = l - r;
        slope_up = 0;
        r = l;
    }
    if (slope >= 16)
        slope = 0;

    if (r < 16) {
        r = 16 - r;
        if (r < 12) {
            sink(r);
            stands();
            return 0;
        }
        going_back = 0;
        if (air || hop)
            return 0;
        if (drop < 3)
            drop++;
        sink(drop_steps[drop]);
        return 0;
    }
    r -= 16;
    if (r >= 14) {
        bump();
        return 0;
    }
    rise(r);
    probe_foot(3);
    if (touched < HIT_SOLID_END || touched >= HIT_NONE)
        return last_touch();
    probe_foot(-3);
    if (touched < HIT_SOLID_END || touched >= HIT_NONE)
        return last_touch();
    stands();
    return 0;
}

/* The first place from the left that has solid ground under both skates and
 * room for the skater. */
void skater_find_ground(void)
{
    uint8_t x = 0x10, y, room, h;

    air_ends();
    going_back = 0;
    stands();
    grounded = 0;
    facing_left = 0;
    going_left = 0;
    air = 1;
    appearing = 2;
    speed = 0;
    do {
        room = 1;
        y = 0x6F;
        for (;;) {
            probe_x = x;
            probe_y = y;
            look_at_probe();
            h = touched;
            probe_x = x + 8;
            look_at_probe();
            if (touched != h) {
                room = 0;
            } else if (h == HIT_NONE || h == HIT_PASS) {
                room++;
            } else {
                if (!h && room >= 3) {
                    set_px(x + 3);
                    skate_y = y + 1;
                    return;
                }
                room = 0;
            }
            if (y < 16)
                break;
            y -= 16;
        }
        x += 8;
    } while (x >= 8);
}

/* --- the picture -----------------------------------------------------------*/

void skater_frame(void)
{
    uint8_t n = 0;
    const uint8_t *w = walks + 5;

    frame_dx = 0;
    if (appearing >= 3) {
        /* The original takes a random number for the noise of a skater that
         * appears, when a part of it is in view. */
        n = appearing >= 8 ? 32 : appearing << 2;
        if (skate_y < 0x6F || (uint8_t)(skate_y + n) < n)
            random8();
        n = 0;
    }
    if (air && appearing < 2) {
        if (air_kind == AIR_SPRING || air_kind == AIR_TRIP) {
            if (spin_step || spin) {
                spin_step = (spin_step - 1) & 3;
                if (!spin_step && air_kind == AIR_SPRING) {
                    points(1);
                }
                frame = spins[spin_step];
                return;
            }
            if (air_kind == AIR_TRIP) {
                frame = air >= 8 ? 9 : 8;
                return;
            }
            frame = walks[3];
            frame_dx = walks[4];
            return;
        }
        if (air_kind == AIR_DROP && grounded) {
            frame = 0x0D;
            return;
        }
        if (air_kind != 3) {
            frame = 0x0C;
            return;
        }
    }
    if (appearing < 2) {
        if (hop && speed) {
            frame = walks[3];
            frame_dx = walks[4];
            return;
        }
        if (ducking) {
            frame = 0x0F;
            return;
        }
        if (throwing) {
            frame = 0x10;
            return;
        }
    }
    if (speed) {
        n = (skate_step & 7) + 1;
        if (pushing) {
            skate_step = (skate_step + 1) & 0x0F;
            n = skate_step;
            if (speed >= 0x20)
                w += 32;
        }
    }
    w += (uint8_t)(n << 1);
    frame = w[0];
    frame_dx = w[1];
}

void skater_reset(void)
{
    set_px(0x80);
    speed = going_left = facing_left = air = air_kind = hop = 0;
    ducking = throwing = appearing = going_back = grounded = spin = 0;
    spin_step = 0;
    hop_key = fire_held = pushing = drop = 0;
    slope = slope_up = 0;
}
