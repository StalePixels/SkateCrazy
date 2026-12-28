/* What the banks share. All of it is in main memory. */
#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include "game/pages.h"

/* --- the state after a pass, for the view ----------------------------------*/

#define VIEW_COLUMNS    16
#define VIEW_ROWS       7
#define VIEW_THINGS     24

typedef struct {
    uint16_t column;            /* the block column in the map, for `prev` */
    uint8_t n;                  /* which thing */
    uint8_t kind;
    uint8_t x, y;               /* as a body */
    uint8_t cut;                /* the ground at y & 0xF0 hides what is below it */
} view_thing_t;

typedef struct {
    uint8_t kind;
    uint8_t x, y;               /* the left and lower edge. x from 0xE8: left of 0 */
    uint8_t flags;              /* BODY_* of rules.h */
} view_body_t;

typedef struct {
    uint8_t value;              /* 0: none */
    uint8_t x, y;
} view_coin_t;

typedef struct {
    uint16_t half;              /* half blocks from the start of the map to the left edge */
    uint8_t tile[VIEW_COLUMNS][VIEW_ROWS];      /* from the block of the left edge, from the ground up */
    uint8_t x;                  /* the skater: the middle, and the lowest row */
    uint8_t y;
    uint8_t frame;              /* 0xFF: none */
    int8_t dx;
    uint8_t left;
    uint8_t appear;
    uint8_t springs;            /* a jump from a spring: turns of the stick count */
    uint8_t things;
    view_thing_t thing[VIEW_THINGS];
    view_body_t body[20];
    view_coin_t coin[10];
} shot_t;

extern shot_t shots[2];
extern uint8_t shot_now;        /* the one of the last pass. The other is the pass before */

typedef struct {
    uint8_t score[2][7];
    uint8_t lives[2];
    uint8_t cans[2];
    uint8_t time[4];            /* minutes, tens, seconds, tenths */
    uint8_t item[7], got[7];
} panel_t;
extern panel_t panel;

/* --- the rules, bank rules -------------------------------------------------*/

enum {
    R_LOAD,                     /* a level is in memory */
    R_LEVEL,                    /* both players at its start */
    R_START,                    /* a life of player b */
    R_BEGIN,                    /* the first half of a pass, with stick b. Bit 7: it turned */
    R_END,                      /* the second half */
    R_LOSE,                     /* the player loses a life. Returns 1 when it was the last */
    R_BONUS,                    /* 100 points for the player of the last life */
    R_SCORES                    /* no score */
};
typedef struct { uint8_t what, b; uint8_t did, end; } ask_t;
extern ask_t ask;
void *rules_entry(void *a);
uint8_t rules_ask(uint8_t what, uint8_t b);

/* --- the view, bank view ---------------------------------------------------*/

enum {
    V_START,                    /* once */
    V_LEVEL,                    /* the pictures of level n are in memory */
    V_LIFE,                     /* the course as the shot has it, from nothing */
    V_PASS,                     /* a new shot */
    V_MAKE,                     /* the next picture, n of 64 on the way to the shot */
    V_SHOW,                     /* in the blanking */
    V_PANEL,                    /* the panel changed: P_* */
    V_TEXT,                     /* a text over the course: text_at, text_colour, n is the phase */
    V_TEXT_OFF,
    V_OFF,                      /* nothing on the screen */
    V_ON,
    V_FIGURE,                   /* the next picture: the skater of the shot, and nothing else */
    V_NO_FIGURE,                /* no sprites. n is 0: the items stay */
    V_NIGHT                     /* n is 1: the course goes, the panel stays. 0: the backdrop is there again */
};
#define P_SCORE  1
#define P_TIME   2
#define P_LIVES  4
#define P_CANS   8
#define P_ITEMS  16
#define P_ALL    31
void *view_entry(void *v);
void view(uint8_t what, uint8_t n);
extern uint8_t view_n;
extern uint8_t player;          /* 0 or 1 */

/* --- the screens of text, bank front ---------------------------------------*/

enum {
    F_START,                    /* once */
    F_TITLE, F_CONTROLS, F_PLAYERS,
    F_HIGH,                     /* returns 1 when a key ended it: the game starts */
    F_LEVEL,                    /* the name of the level */
    F_BONUS,                    /* the end of a player's game: the bonus, then the high scores */
    F_NEXT,                     /* the menu after a level. Returns 1: again, 2: next */
};
void *front_entry(void *v);
uint8_t front(uint8_t what, uint8_t n);
extern uint8_t front_what;      /* the screen that is on, for the tests. 0xFF: none */
extern uint8_t front_n;
extern uint8_t front_result;

/* A string of the original for V_TEXT: its address. */
extern uint16_t text_at;
extern uint8_t text_colour;
extern char text_copy[24];      /* its characters */

/* --- options ---------------------------------------------------------------*/

extern uint8_t controls;        /* 0 to 3, as in the menu */
extern uint8_t two_players;
extern uint8_t level;           /* 0 to 3 */
extern uint8_t high_names[10][3];
extern uint8_t high_scores[10][7];

void game(void);                        /* game.c. It does not return */

/* --- machine.c -------------------------------------------------------------*/

extern volatile uint8_t frames;         /* counts in the interrupt */
extern uint8_t sixty;
extern uint16_t shown, missed;          /* pictures, and frames with none. For tests */
void machine_on(void);
void wait_frame(void);                  /* to the next frame */
void wait_steps(uint8_t n);             /* n fiftieths of a second */
extern uint8_t step_part;               /* sixths of a step for each frame: 6, or 5 at 60 Hz */
void rom_back(void);
uint8_t load(uint8_t group);            /* load_group with the ROM in place. No return after an error */


uint8_t stick(void);                    /* STICK_* of rules.h */
uint8_t any_key(void);
uint8_t digit_key(void);                /* 1 to 4, or 0 */
uint8_t key_row(uint8_t high);          /* a half row, 1 for each key that is down */
void keys_up(void);                     /* waits until no key is down */
void key_wait(void);                    /* a new key */
uint8_t stick_turns(void);              /* see the page of the spin in docs/map.md */

/* Bytes of the original, by address. orig_page maps nothing for good. */
void orig_copy(void *to, uint16_t at, uint16_t length);

/* --- sound.c ---------------------------------------------------------------*/

void sound_on(void);                    /* the data, once */
void sound_play(uint8_t n);
void sound_tick(void);                  /* 50 times a second, in the interrupt */
void sound_quiet(void);

#endif

/* --- text.c ----------------------------------------------------------------*/

/* The original's letters are 8 x 14. A text turns over about its middle: phase 0
 * is the letter, 5 is a line, 10 is the letter upside down. */
#define GLYPH_WIDE  8
#define GLYPH_HIGH  14
void text_on(void);                     /* once: the original's table of the phases */
void glyph_get(char c, uint8_t *to);    /* 112 indexes, PIC_TRANSPARENT where there is nothing */
void glyph_rows(uint8_t phase, uint8_t *rows);  /* for each of 14 lines its row, or 0xFF */
/* A text of the original: x and y, then characters to '|'. In text_copy, with no
 * '|'. text_x and text_y are its place in the 256 x 192 area, from the top. */
void text_get(uint16_t at);
extern uint8_t text_x, text_y;
/* The 9-bit colour of shade 0 to 7 of a Spectrum colour, as two bytes. */
uint16_t shade9(uint8_t colour, uint8_t shade);
/* The upper half of the Layer 2 palette: the colours of the lower half that show
 * over the sprites, or 16 colours of text, 8 shades each. */
void palette_front(void);
void palette_text(void);
#define TEXT_INK    128
void palette_put(uint8_t select, uint8_t index, uint16_t colour);
#define PAL_L2      0x10
#define PAL_SPRITES 0x20
#define PAL_TILES   0x30
