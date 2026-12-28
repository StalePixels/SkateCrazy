/* One pass of the course, the clock, the score, and the original's tables. */
#include <string.h>
#include "inside.h"

player_t me;
uint8_t pass_did, sounds[8], sound_count, out_of_time;

uint8_t panel_right;
static uint8_t new_life;        /* one life a pass is the most */

void sound(uint8_t n)
{
    if (sound_count != sizeof sounds)
        sounds[sound_count++] = n;
}

/* --- random numbers --------------------------------------------------------*/

uint16_t random_at;

uint8_t random8(void)
{
    random_at = (random_at + 0x0103) & 0x07FF;
    return rom_byte(0x0C00 + random_at);
}

/* --- the score -------------------------------------------------------------*/

void score_add(uint8_t digit)
{
    pass_did |= DID_SCORE;
    for (;;) {
        probe_x -= 8;
        if (digit == 2 && !new_life) {
            new_life = 1;
            me.lives++;
            pass_did |= DID_LIFE;
            sound(8);
        }
        if (me.score[digit] != 9) {
            me.score[digit]++;
            return;
        }
        me.score[digit] = 0;
        if (!digit)
            return;
        digit--;
    }
}

/* 100 points at the end of a game. They give no life. */
void score_bonus(void)
{
    new_life = 1;
    score_add(4);
}

/* 1 to 4: 10, 100, 500, 1000, with a coin at the skater. 0: 10 with no coin.
 * Bit 7: the coin is there already. */
void points(uint8_t value)
{
    uint8_t n = 1, v = value & 0x7F;

    if (v && v == value)
        coin_new(v, (uint8_t)(skate_x >> 8), skate_y + 0x18);
    if (v == 3)
        n = 5;
    /* The original draws the digits with the same place as its probes. The next
     * probe of the pass then looks there, so a balloon can count twice. */
    do {
        probe_x = panel_right - (v < 2 ? 8 : v == 4 ? 24 : 16);
        score_add(v < 2 ? 5 : v == 4 ? 3 : 4);
    } while (--n);
}

/* --- the clock -------------------------------------------------------------*/

static void clock_ticks(void)
{
    if (appearing)
        return;
    if (++me.tenths != 10)
        return;
    me.tenths = 0;
    if (++me.seconds != 10)
        return;
    me.seconds = 0;
    if (++me.tens != 6)
        return;
    me.tens = 0;
    if (++me.minutes != 10)
        return;
    me.lives = 0;
    out_of_time = 1;
    pass_did |= DID_DIE;
}

/* --- the pass --------------------------------------------------------------*/

static uint8_t cut_short;       /* the original leaves out the rest of the pass */

void rules_begin(uint8_t stick)
{
    pass_did = 0;
    sound_count = 0;
    cut_short = 1;
    clock_ticks();
    if (pass_did & DID_DIE)
        return;
    new_life = 0;
    skater_stick(stick);
    if (pass_did & DID_DIE)
        return;
    course_scroll();
    if (course_spawn() || pass_did & DID_FINISH)
        return;
    course_things();
    cut_short = 0;
}

void rules_end(void)
{
    uint8_t stop = 0;

    if (cut_short)
        return;
    course_bodies();
    if (appearing)
        going_back = 0;
    else
        stop = skater_lands();
    if (stop == 2)
        return;
    if (!skate_y)
        grounded = 1;
    pass_did |= DID_DRAW;
    skater_remembers();
    skater_frame();
    course_coins();
}

void rules_pass(uint8_t stick)
{
    rules_begin(stick);
    rules_end();
}

/* Twice at the start of a life, before the first pass. */
static void look_around(void)
{
    cut_short = course_spawn() || pass_did & DID_FINISH;
    if (!cut_short)
        course_things();
    rules_end();
}

void rules_start(void)
{
    uint8_t n;

    pass_did = 0;
    sound_count = 0;
    new_life = 0;
    out_of_time = 0;
    course_reset();
    skater_reset();
    scrolling = 1;
    for (n = 5; n; n--)
        course_scroll();
    scrolling = 0;
    appearing = 2;
    air = 1;
    look_around();
    skater_find_ground();
    look_around();
    scrolling = 0;
    push_backs = 0;
}

/* --- the original's tables -------------------------------------------------*/

static void copy_bits(uint8_t *to, uint8_t each, uint16_t set, uint8_t step, uint8_t count)
{
    uint16_t entry = set + 4, at;

    for (; count; count--, entry += step, to += each) {
        orig_copy(&at, entry, 2);
        orig_copy(to, set + at + 4, each);
    }
}

void rules_load(void)
{
    uint8_t n, k;
    uint16_t at;

    orig_copy(map, 0x6700, MAP_SIZE);
    orig_copy(thing_start, 0x6600, THINGS);
    orig_copy(things, 0x7CFD, 47 * 8);
    memset(things + 47, 0, sizeof things[0]);
    orig_copy(tile_hit, 0x7303, sizeof tile_hit);
    orig_copy(air_sizes, 0x9B9C, 7);
    for (n = 0; n != 7; n++) {
        orig_copy(&at, 0x9BA3 + (n << 1), 2);
        k = air_sizes[n];
        orig_copy(air_steps[n], at, k);
    }
    orig_copy(drop_steps, 0xA3B1, 4);
    orig_copy(hop_steps, 0xA3E5, 9);
    orig_copy(arc_steps, 0x933E, 13);
    orig_copy(spawns, 0x88AB, 20);
    orig_copy(spins, 0xB963, 4);
    orig_copy(walks, 0xBC8C, sizeof walks);
    copy_bits(tile_bits[0], 32, 0xC500, 4, TILES);
    copy_bits(thing_bits[0], 32, 0xC200, 4, THING_KINDS);
    copy_bits(body_bits[0], 72, 0xBF00, 2, BODY_KINDS);
}
