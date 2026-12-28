/* The rules of the course: what happens in one pass. docs/map.md has the
 * formulas. Nothing here draws. The view reads the state between two passes.
 *
 * Coordinates are those of the play area: x from 0 to 223 from the left, y from
 * 0 to 111 from the bottom. */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>

/* --- the original's data ---------------------------------------------------
 *
 * rules_load copies it from the original's memory with orig_copy, which the
 * program supplies: `at` is an address of the original. */
void orig_copy(void *to, uint16_t at, uint16_t length);
/* A byte of the 48K ROM, 0x0C00 to 0x13FF: the original's random numbers. */
uint8_t rom_byte(uint16_t at);

#define MAP_SIZE    2816
#define MAP_END     0xFE        /* after the last column */
#define MAP_HEIGHT  0xFF        /* a new column height, 4 bytes */
#define TILES       82
#define THINGS      48          /* things that stand in the map */
#define THING_KINDS 15
#define BODIES      20          /* things that move: 10 of the course, 10 thrown */
#define BODY_KINDS  10
#define COINS       10
#define PAST        30          /* positions that a crash can go back to */

#define TILE_THING  0x50        /* a map code from here is thing n - 0x50 */
#define TILE_CAN    0x05
#define TILE_BALL   0x4F
#define TILE_TICK   0x43
#define TILE_CROSS  0x04

typedef struct {
    uint8_t kind;               /* bit 7: it is there. The rest: its picture */
    uint8_t anim;               /* high: sequence, low: place in it */
    uint8_t move;               /* step, bit 3 down, bits 4 and 5 how it repeats */
    uint8_t count;              /* high: length, low: steps done */
    uint8_t flags;
    uint8_t first;              /* the kind at the start */
    uint8_t y;                  /* bit 7: cut at the ground of its block */
    uint8_t spare;
} thing_t;

#define BODY_GROUND 0x80        /* falls and lies on the course */
#define BODY_BALL   0x40        /* thrown at the player */
#define BODY_CAN    0xC0        /* thrown by the player */

typedef struct {
    uint8_t kind;               /* 0: free */
    uint8_t x, y;
    uint8_t frame;              /* bit 7: to the left */
    uint8_t flags;              /* BODY_*, or 0 for a puff of smoke */
    uint8_t fall;               /* rows a pass */
} body_t;

typedef struct {
    uint8_t left;               /* passes to go, 0: free */
    uint8_t value;              /* 1 to 4: 10, 100, 500, 1000 */
    uint8_t x, y;
} coin_t;

/* What a player keeps from one life to the next. */
typedef struct {
    uint16_t place;             /* twice the bytes into the map, and 1 for a half block more */
    uint16_t half;              /* half blocks from the start of the course */
    uint8_t score[7];           /* digits, the largest first */
    uint8_t lives;
    uint8_t minutes, tens, seconds, tenths;     /* digits */
    uint8_t height;             /* of the column at `place`, less 1 */
    uint8_t spawn_state, spawn_wait, spawn;     /* the falling things */
    uint8_t spawn_rec[4];
    uint8_t item[7];            /* the tiles to collect */
    uint8_t got[7];             /* TILE_CROSS or TILE_TICK */
    uint8_t cans;               /* 0 to 50 */
    uint8_t scrolled;           /* half blocks since the last 10 points */
} player_t;

/* --- the state of the course ----------------------------------------------*/

extern player_t me;
extern thing_t things[THINGS];
extern body_t bodies[BODIES];
extern coin_t coins[COINS];

extern uint16_t skate_x;        /* 8.8 */
extern uint8_t skate_y;
extern uint8_t speed;           /* 0 to 0x3C */
extern uint8_t going_left, facing_left;
extern uint8_t air;             /* 0: on the ground. Else the step of `air_kind` */
extern uint8_t air_kind;        /* AIR_* */
extern uint8_t hop;             /* the step of a hop */
extern uint8_t ducking, throwing;
extern uint8_t appearing;          /* 0: whole. 2 to 0x18: the skater appears. 1: crashed */
extern uint8_t going_back;            /* going back after a crash */
extern uint8_t grounded;
extern uint8_t scrolling;
extern uint8_t spin;            /* the stick turned: another turn of a spin */
extern uint8_t frame;           /* the picture of the skater */
extern int8_t frame_dx;         /* how far it is moved, in the way the skater faces */
extern uint8_t spin_step, skate_step;

#define AIR_DROP     0          /* off the edge after a crash */
#define AIR_TRIP     1          /* over an obstacle */
#define AIR_FALL     2          /* and 4 and 6: the end of a life */
#define AIR_SHOCK    4
#define AIR_SPRING   5
#define AIR_SINK     6

/* The stick, as in the original. */
#define STICK_FIRE   0x01
#define STICK_DOWN   0x02
#define STICK_UP     0x04
#define STICK_RIGHT  0x08
#define STICK_LEFT   0x10

/* What a pass did, for the sound and the panel. */
#define DID_DRAW     0x01       /* the original shows a new picture */
#define DID_SCROLL   0x02
#define DID_SCORE    0x04
#define DID_ITEM     0x08
#define DID_CANS     0x10
#define DID_LIFE     0x20       /* one more */
#define DID_DIE      0x40       /* the end of a life */
#define DID_FINISH   0x80       /* the end of the course */
extern uint8_t pass_did;
extern uint8_t sounds[8], sound_count;  /* in the order they start, 1 to 8 */

/* The data of a level. Call it when the level is in memory. */
void rules_load(void);
/* The start of a life. `me` says where. The skater falls in at the first place
 * that has ground. */
void rules_start(void);
/* One pass with this stick. DID_* is in `pass_did`. */
void rules_pass(uint8_t stick);
/* The same in two parts: the stick, the scroll and the things, then the bodies
 * and the skater. `pass_did` is complete after the second. */
void rules_begin(uint8_t stick);
void rules_end(void);
/* 1 when the clock went past its end. */
extern uint8_t out_of_time;
/* Where the score of the player ends on the panel: 0x30, or 0xE8 for player 2. */
extern uint8_t panel_right;
void score_add(uint8_t digit);  /* one more of the digit, 0 to 6 */
void score_bonus(void);
uint8_t random8(void);
extern uint16_t random_at;

#endif
