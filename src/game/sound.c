/* The sounds, on the AY. The original has 8 of them. Each is a stream of two
 * bytes for each fiftieth of a second:
 *
 *   volume in the high four bits, noise period in the low ones, 0 for no noise
 *   half the tone's period, less 1. 0xFF: no tone
 *
 * A 0 in place of the first byte ends it. A new sound stops the one that plays.
 * The original has a second channel, and never comes to use it. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "game/game.h"
#include "spooge.h"

/* The original moves its player to 0xC000. On the tape that is 0xF23C. */
#define MOVED       (0xF23C - 0xC000)
#define DATA_FIRST  0xF3B0      /* the addresses of the streams, from number 0 */
#define DATA_SIZE   0x011E
#define LIFE_AT     0x2C70      /* the sound of a new life: the original plays the ROM */
#define LIFE_SIZE   50          /* 24 frames, as on a 128K */

static uint8_t data[DATA_SIZE + LIFE_SIZE];

static const uint8_t *playing;  /* 0: silent */

volatile uint8_t asked[4];         /* a ring. Not static: the tests ask for sounds */
volatile uint8_t asked_in, asked_out;

static void ay(uint8_t reg, uint8_t value)
{
    z80_outp(0xFFFD, reg);
    z80_outp(0xBFFD, value);
}

void sound_on(void)
{
    orig_copy(data, DATA_FIRST, DATA_SIZE);
    rom_back();
    memcpy(data + DATA_SIZE, AT(LIFE_AT), LIFE_SIZE - 2);
    data[DATA_SIZE + LIFE_SIZE - 2] = 0;
    sound_quiet();
}

void sound_play(uint8_t n)
{
    asked[asked_in & 3] = n;
    ++asked_in;
}

static void start(uint8_t n)
{
    if (n == 8)
        playing = data + DATA_SIZE;
    else
        playing = data + (uint16_t)(*(uint16_t *)(data + ((uint16_t)n << 1)) + MOVED - DATA_FIRST);
}

void sound_tick(void)
{
    uint8_t v;
    uint16_t period;

    while (asked_out != asked_in) {
        start(asked[asked_out & 3]);
        ++asked_out;
    }
    if (!playing)
        return;
    v = *playing++;
    ay(9, v >> 4);
    if (!v) {
        playing = 0;
        ay(7, 0x78);
        return;
    }
    v &= 0x0F;
    ay(6, v);
    period = (uint16_t)(uint8_t)(*playing++ + 1) << 1;
    ay(2, (uint8_t)period);
    ay(3, (uint8_t)(period >> 8));
    ay(7, v ? 0x68 : 0x78);
}

void sound_quiet(void)
{
    uint8_t n;

    intrinsic_di();
    playing = 0;
    asked_out = asked_in;
    for (n = 8; n != 11; ++n)
        ay(n, 0);
    ay(7, 0x78);
    intrinsic_ei();
}
