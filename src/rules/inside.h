/* What the files of the rules share. */
#ifndef RULES_INSIDE_H
#define RULES_INSIDE_H

#include "rules.h"

/* What is drawn in a column of blocks, in the original's order: a later one
 * covers an earlier one. */
#define COLUMN_MAX  8
typedef struct {
    const uint8_t *bits;
    uint8_t top, rows;
} stack_t;

/* The map, the pixels that the ground is made of, and the cells: too large for
 * the bank. On the Next they are in a page of their own, at 0x0000 while the
 * rules run. On another computer they are arrays (test/rules/host.c). */
#ifdef __SDCC
#define COURSE(at)  ((uint8_t *)(uint16_t)(at))
#define map         COURSE(0x0100)
#define tile_bits   ((uint8_t (*)[32])COURSE(0x0C00))
#define thing_bits  ((uint8_t (*)[32])COURSE(0x1640))
#define body_bits   ((uint8_t (*)[72])COURSE(0x1820))
#define stack       ((stack_t (*)[COLUMN_MAX])COURSE(0x1B00))
#define cells       COURSE(0x1D00)
#else
extern uint8_t map[MAP_SIZE], tile_bits[TILES][32], thing_bits[THING_KINDS][32], body_bits[BODY_KINDS][72];
extern stack_t stack[16][COLUMN_MAX];
extern uint8_t cells[];
#endif

/* What each cell of 8 x 8 of the play area has: the map code of a tile or a
 * thing, or HIT_BODY + n for a body. Row 0 is the top row. The rows above and
 * below it exist because a tile or a body at the edge writes there. */
#define CELLS_WIDE  32
#define CELLS       (14 * CELLS_WIDE)
#define CELL_EDGE   64


/* Behaviour codes: the original's table for the codes of tiles and of things. */
#define HIT_SOLID_END 0x10      /* below this, set pixels are ground */
#define HIT_PASS    0x17
#define HIT_NONE    0x7F
#define HIT_BODY    0x80

extern uint8_t touched;             /* the behaviour at the last probe */
extern uint8_t hit_code;        /* its map code */
extern uint8_t *hit_cell;
extern uint8_t probe_x, probe_y;
void look_at_probe(void);               /* what is at probe_x, probe_y */
/* Not 0: ground is there. The original tests the pixels at the set bits of the
 * tile's own number, among the 8 around the probe. This decides how high the
 * ground is, so it is the same here. */
uint8_t ground_here(void);
extern uint8_t hit_mask;

/* The original's tables, in the bank. */
extern uint8_t tile_hit[0xAD];  /* from 0x7303: tiles, then things, then animations */
extern uint8_t air_sizes[7];
extern uint8_t air_steps[7][28];
extern uint8_t hop_steps[9], drop_steps[4], arc_steps[13], spawns[20];
extern uint8_t walks[70], spins[4];
extern uint8_t thing_start[THINGS];

extern uint8_t push_backs;      /* balls since the last scroll */

/* course.c: the map, things and bodies of one pass. */
void course_reset(void);
void course_scroll(void);
uint8_t course_spawn(void);     /* 1: the original leaves the rest of the pass out */
void course_things(void);
void course_bodies(void);
void coin_new(uint8_t value, uint8_t x, uint8_t y);
void course_coins(void);
body_t *body_free(uint8_t first);
uint8_t *map_at_probe(void);    /* the tile of the last probe in the map, or 0 */
extern uint8_t map_lost;        /* map_at_probe reached the end of the map */
uint8_t *map_step(uint8_t *at); /* the next code after `at`, past a header */
extern uint8_t column_high;          /* the height that map_next keeps */
uint8_t *map_next(uint8_t *at); /* the column after the one of `at`, or 0 at the end */

/* The things in view, in the order of the columns, for the view. */
#define SEEN 24
typedef struct { uint8_t column, n, kind, y; } seen_t;
extern seen_t seen[SEEN];
extern uint8_t seen_count;

/* skater.c */
void skater_reset(void);
void skater_stick(uint8_t stick);
uint8_t skater_lands(void);     /* 2: the rest of the pass is left out */
void skater_find_ground(void);
void skater_remembers(void);
void skater_frame(void);
void points(uint8_t value);     /* with a coin, 1 to 4 */
void sound(uint8_t n);

#endif
