/* The game: the screens, the levels, the lives, and the passes of a life. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "mem/mem.h"
#include "game/game.h"
#include "rules/rules.h"
#include "spooge.h"

#define S_GAME_OVER 0x8F78
#define S_NO_TIME   0x8F84
#define S_ONE       0x8F5E
#define S_TWO       0x8F6B

/* How a life ends. */
#define END_LOST    0
#define END_LEVEL   1
#define END_QUIT    2

static void show(void)
{
    wait_frame();
    view(V_SHOW, 0);
}

/* A text over the course: 40 steps of 2 frames. It comes up as a line, turns over
 * once, and stays. */
static void text_over(uint16_t at, uint8_t colour)
{
    uint8_t n, phase = 5, step = 1;

    text_get(at);
    text_colour = colour;
    for (n = 40; n; --n) {
        view(V_TEXT, phase);
        wait_steps(1);
        show();
        if (phase) {
            phase += step;
            if (phase == 10)
                step = (uint8_t)-1;
        }
    }
    view(V_TEXT_OFF, 0);
    show();
}

/* P waits for P again. Q ends the game. E, T, U and O together, with no R, Y or
 * I, end the level: the original has this. */
static uint8_t other_keys(void)
{
    uint8_t p = key_row(0xDF), q = key_row(0xFB);

    if ((p & 0x0A) == 0x0A && !(p & 0x14) && (q & 0x14) == 0x14 && !(q & 0x08))
        return 1 + END_LEVEL;
    if (!(p & 1))
        return 0;
    sound_quiet();
    while (key_row(0xDF) & 1)
        ;
    for (;;) {
        if (key_row(0xFB) & 1)
            return 1 + END_QUIT;
        if (key_row(0xDF) & 1)
            break;
    }
    while (key_row(0xDF) & 1)
        ;
    return 0;
}

/* A pass is 6 steps of a fiftieth of a second: 36 parts, 6 or 5 a frame. */
#define PASS_PARTS  36

static uint8_t panel_changes(uint8_t did)
{
    uint8_t p = P_TIME;

    if (did & DID_SCORE)
        p |= P_SCORE;
    if (did & DID_LIFE)
        p |= P_LIVES;
    if (did & DID_CANS)
        p |= P_CANS;
    if (did & DID_ITEM)
        p |= P_ITEMS;
    return p;
}

static uint8_t life(void)
{
    uint8_t part, now, last_frame, turned = 0, begun = 1, held, k;

    view(V_NIGHT, 1);
    show();
    wait_steps(40);
    rules_ask(R_START, 0);
    view(V_LIFE, 0);
    view(V_NIGHT, 0);
    view(V_PANEL, P_ALL);
    view(V_MAKE, 64);
    view(V_ON, 0);
    show();
    text_over(player ? S_TWO : S_ONE, 5);

    held = stick();
    part = PASS_PARTS;
    rules_ask(R_BEGIN, held);
    last_frame = frames;
    for (;;) {
        /* The rules of the next pass, in two halves, while the last pictures of
         * this pass show. */
        if (part >= PASS_PARTS) {
            part -= PASS_PARTS;
            if (!begun) {                           /* late pictures took its turn */
                k = other_keys();
                if (k)
                    return k - 1;
                rules_ask(R_BEGIN, stick());
            }
            begun = 0;
            rules_ask(R_END, 0);
            if (ask.did & DID_FINISH)
                return END_LEVEL;
            if (ask.did & DID_DIE) {
                if (ask.end)
                    text_over(S_NO_TIME, 2);
                return END_LOST;
            }
            view(V_PASS, 0);
            view(V_PANEL, panel_changes(ask.did));
        } else if (!begun && part + step_part >= PASS_PARTS) {
            k = other_keys();
            if (k)
                return k - 1;
            rules_ask(R_BEGIN, stick() | held | turned);
            begun = 1;
        } else if (part + 2 * step_part >= PASS_PARTS) {
            turned = shots[shot_now].springs && stick_turns() ? 0x80 : 0;
        }
        held = stick();
        part += step_part;
        view(V_MAKE, part >= PASS_PARTS ? 64 : (uint8_t)((uint16_t)part * 57 >> 5));
        /* A picture that is late leaves out frames, and no time. */
        now = frames - last_frame;
        if (now) {
            missed += now;
            part += now * step_part;
        }
        now = frames;
        while (now == frames)
            ;
        last_frame = frames;
        view(V_SHOW, 0);
        ++shown;
    }
}

/* One level, for one player or two in turns. */
static uint8_t level_plays(void)
{
    uint8_t alive = two_players ? 3 : 1, end;

    view(V_OFF, 0);
    front(F_LEVEL, 0);
    load(GROUP_LEVEL1 + (level << 1));
    load(GROUP_MAP1 + (level << 1));
    rules_ask(R_LOAD, 0);
    rules_ask(R_LEVEL, 0);
    player = 0;
    view(V_OFF, 0);
    view(V_LEVEL, 0);
    for (;;) {
        end = life();
        sound_quiet();
        if (end != END_LOST)
            return end;
        if (rules_ask(R_LOSE, 0)) {
            text_over(S_GAME_OVER, 7);
            view(V_OFF, 0);
            front(F_BONUS, 0);
            alive &= ~(1 << player);
            if (!alive)
                return END_LOST;
        }
        if (alive & (2 >> player))
            player ^= 1;
    }
}

static void ending(void)
{
    view(V_OFF, 0);
    load(GROUP_ENDING);
    load_palette(SET_ENDING, RPC_SELECT_LAYER_2_PALETTE_0);
    ZXN_WRITE_REG(0x1C, 0x01);
    ZXN_WRITE_REG(0x18, 0);
    ZXN_WRITE_REG(0x18, 255);
    ZXN_WRITE_REG(0x18, 0);
    ZXN_WRITE_REG(0x18, 191);
    ZXN_WRITE_REG(0x16, 0);
    ZXN_WRITE_REG(0x12, 31);            /* pages 62 to 67 */
    ZXN_WRITE_REG(0x69, 0x80);
    key_wait();
    ZXN_WRITE_REG(0x69, 0x00);
    ZXN_WRITE_REG(0x12, SPO_L2_BANK);
    rom_back();
    load_palette(SET_WORLD, RPC_SELECT_LAYER_2_PALETTE_0);
}

void game(void)
{
    uint8_t end;

    load(GROUP_MAIN);
    load(GROUP_SOUND);
    load(GROUP_FONT);
    load(GROUP_ICONS);
    load(GROUP_FIGURES);
    ZXN_WRITE_REG(0x69, 0x00);
    load_palette(SET_WORLD, RPC_SELECT_LAYER_2_PALETTE_0);
    load_palette(SET_SPRITES, RPC_SELECT_SPRITES_PALETTE_0);
    machine_on();
    sound_on();
    text_on();
    view(V_START, 0);
    front(F_START, 0);
    for (;;) {
        do {
            front(F_TITLE, 0);
            front(F_CONTROLS, 0);
            front(F_PLAYERS, 0);
        } while (!front(F_HIGH, 0));
        rules_ask(R_SCORES, 0);
        for (level = 0;; ++level) {
            end = level_plays();
            if (end != END_LEVEL)
                break;
            if (level == 3) {
                ending();
                break;
            }
            if (front(F_NEXT, 0) == 1)
                break;
        }
        view(V_OFF, 0);
        level = 0;
    }
}
