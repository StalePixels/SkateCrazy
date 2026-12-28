/* What the files of the view share. */
#ifndef VIEW_INSIDE_H
#define VIEW_INSIDE_H

#include <stdint.h>
#include "game/game.h"

/* --- the screen ------------------------------------------------------------
 *
 * The play area is 224 x 112, from pixel (0, 16) of the 256 x 192 area.
 *
 * Layer 2 has the tiles, in a ring of 256 pixels that NextReg 0x16 scrolls. Its
 * clip window is the play area. Air is transparent, and shows the backdrop: the
 * tilemap, which the copper scrolls slower in those lines. The tilemap has the
 * panel too. Sprites have what moves, and the column of items at the right.
 * Tiles in front of the skater use the upper 128 colours of Layer 2, which have
 * the priority bit. */
#define PLAY_TOP        16
#define PLAY_WIDE       224

/* The sprite patterns, 4 bits a pixel. */
#define PAT_SKATER      0       /* 6 */
#define PAT_CUT         6       /* 10: things that the ground hides in part */
#define PAT_THINGS      16      /* 15 */
#define PAT_BODIES      31      /* 5 x 4 */
#define PAT_COINS       51      /* 4 x 2 */
#define PAT_SMOKE       59      /* 3 */
#define PAT_CAN         62
#define PAT_BALL        63
#define PAT_ITEMS       64      /* 7, the cross, the tick, black */
#define PAT_TEXT        74      /* 12 */

/* The first sprites are fixed: the column of items, then a text. */
#define SPR_ITEMS       0       /* 21 */
#define SPR_TEXT        21      /* 12 */
#define SPR_WORLD       33

/* The index that no 4-bit picture shows: the low half of 0xE3. */
#define CLEAR4          3

extern uint8_t attributes[128 * 5];
void sprite_put(uint8_t n, uint16_t x, uint8_t y, uint8_t pattern, uint8_t flags);
#define FLIP            0x08
void patterns_from(const uint8_t *from, uint8_t first, uint16_t bytes);  /* to pattern RAM */
void pattern_fill(uint8_t bytes);       /* rows of nothing, after patterns_from */
/* 16 x 16 pixels of a picture as a pattern. Pixels after `wide` and `high` are
 * nothing. */
void pack(uint8_t *to, const uint8_t *from, uint8_t row, uint8_t wide, uint8_t high);

typedef struct { uint8_t page; uint16_t at; uint8_t w, h, colours; } figure_t;
void figure_get(uint16_t pic, figure_t *f);     /* and maps it at WIN_FROM */

/* world.c */
void world_start(void);
void world_level(void);
void world_life(void);
void world_pass(void);
void world_make(uint8_t n);
void world_show(void);
void world_figure(void);
void world_nothing(uint8_t all);          /* no sprites, or only the items */
void world_text(uint8_t phase);
void world_text_off(void);

/* panel.c */
void panel_start(void);
void panel_level(void);
void panel_draw(uint8_t what);
void panel_night(uint8_t on);

/* tile16.asm */
void tile16(uint8_t *to, const uint8_t *from) __z88dk_callee __preserves_regs(iyl,iyh);
void tile16_clear(uint8_t *to) __z88dk_fastcall __preserves_regs(iyl,iyh);
void dots8(uint8_t *p, uint16_t seed) __z88dk_callee __preserves_regs(iyl,iyh);
void attributes_out(void) __preserves_regs(iyl,iyh);

#endif
