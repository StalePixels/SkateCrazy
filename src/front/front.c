/* The screens of text: title, menus, high scores, bonus. They are on Layer 2,
 * with no tilemap behind them. All texts, places and tables are the original's. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "game/game.h"
#include "rules/rules.h"
#include "spooge.h"

/* The original's texts: x, y, characters. */
#define S_HIGH      0x751B
#define S_AGAIN     0x752D
#define S_NEXT      0x753D
#define S_CONTROLS  0x755E      /* 4, one after the other */
#define S_PLAYERS   0x7598      /* 2 */
#define S_MAKER     0x75BA
#define S_CREDITS   0x75D1      /* 7 */
#define S_NAME      0x7A9A
#define S_LEVELS    0x8F92      /* 4 addresses */
#define S_SCORE     0x8F3B      /* these two have no x and y */
#define S_BONUS     0x8F45
#define NAMES       0x7E8B      /* 10 of 8 bytes, then 10 scores of 8 */
#define SCORES      0x7EDB
#define WALKS       0xBC8C      /* the original's steps of the skate: picture and place */
#define WAVE        0xBCD1      /* 16 colours that go down the high scores, 8 later those of the title */

/* Colours of text. */
#define WHITE       7
#define CYAN        5
#define YELLOW      6
#define GREEN       4
#define MAGENTA     3

/* --- Layer 2 ---------------------------------------------------------------*/

static uint8_t *line_at(uint8_t x, uint8_t y)
{
    ZXN_WRITE_MMU0(PAGE_L2 + (y >> 5));
    return AT(WIN_TO + ((uint16_t)(y & 0x1F) << 8) + x);
}

static void area_clear(uint8_t x, uint8_t y, uint8_t wide, uint8_t high)
{
    for (; high; --high, ++y)
        memset(line_at(x, y), 0, wide);
}

/* A screen with nothing on it. `play`: only the play area, and the panel stays. */
static void screen(uint8_t play)
{
    uint8_t y = 0;

    ZXN_WRITE_REG(0x69, 0x00);
    view(V_NO_FIGURE, !play);
    ZXN_WRITE_REG(0x1C, 0x01);
    ZXN_WRITE_REG(0x18, 0);
    ZXN_WRITE_REG(0x18, play ? 223 : 255);
    ZXN_WRITE_REG(0x18, play ? 16 : 0);
    ZXN_WRITE_REG(0x18, play ? 127 : 191);
    ZXN_WRITE_REG(0x16, 0);
    do {
        memset(line_at(0, y), 0, 255);
        *line_at(255, y) = 0;
    } while (++y != 192);
    palette_text();
    ZXN_WRITE_REG(0x15, 0x41);
    if (!play)
        ZXN_WRITE_REG(0x6B, 0x00);
    ZXN_WRITE_REG(0x69, 0x80);
}

/* --- letters ---------------------------------------------------------------*/

static uint8_t rows[11][GLYPH_HIGH];    /* for each phase */
static uint8_t glyphs[36][GLYPH_WIDE * GLYPH_HIGH];     /* A to Z, 0 to 9 */

static const uint8_t *glyph_of(char c)
{
    if (c >= 'A' && c <= 'Z')
        return glyphs[c - 'A'];
    if (c >= '0' && c <= '9')
        return glyphs[c - '0' + 26];
    return 0;
}

/* ink: the colour of a text. From 0x80, what the high scores use: an index for
 * each two lines of the screen, 16 of them. */
static void letter(char c, uint8_t x, uint8_t y, uint8_t phase, uint8_t ink)
{
    const uint8_t *g = glyph_of(c), *from, *r;
    uint8_t n, k, base, *to;

    if (!g || x > 248)
        return;
    r = rows[phase];
    base = TEXT_INK + (ink << 3);
    for (n = 0; n != GLYPH_HIGH; ++n, ++y) {
        if (y > 191)
            return;
        to = line_at(x, y);
        if (r[n] == 0xFF) {
            memset(to, 0, GLYPH_WIDE);
            continue;
        }
        from = g + (r[n] << 3);
        if (ink & 0x80) {
            base = ink + (y >> 1 & 0x0F);
            for (k = GLYPH_WIDE; k; --k, ++from)
                *to++ = *from == PIC_TRANSPARENT || !*from ? 0 : base;
            continue;
        }
        for (k = GLYPH_WIDE; k; --k, ++from)
            *to++ = *from == PIC_TRANSPARENT || !*from ? 0 : base + (*from & 7);
    }
}

static void text(uint8_t x, uint8_t y, const char *s, uint8_t phase, uint8_t ink)
{
    for (; *s; ++s, x += 8)
        letter(*s, x, y, phase, ink);
}

static void logo(uint8_t x, uint8_t y, uint8_t ink)
{
    pic_t p;
    const uint8_t *from;
    uint8_t *to, k, n, base = TEXT_INK + (ink << 3);

    pic_get(PIC_FIGURES_LOGO, &p);
    ZXN_WRITE_MMU1(p.page);
    from = AT(WIN_FROM + p.off);
    for (n = (uint8_t)p.h; n; --n, ++y) {
        to = line_at(x, y);
        for (k = (uint8_t)p.w; k; --k, ++from)
            *to++ = *from == PIC_TRANSPARENT || !*from ? 0 : base + (*from & 7);
    }
}

/* The next text after the one at `at`. */
static uint16_t after(uint16_t at)
{
    return at + strlen(text_copy) + 3;
}

static void start(void)
{
    uint8_t n;

    for (n = 0; n != 11; ++n)
        glyph_rows(n, rows[n]);
    for (n = 0; n != 26; ++n)
        glyph_get('A' + n, glyphs[n]);
    for (n = 0; n != 10; ++n)
        glyph_get('0' + n, glyphs[n + 26]);
    for (n = 0; n != 10; ++n) {
        orig_copy(high_names[n], NAMES + (n << 3), 3);
        memset(high_scores[n], 0, 7);
    }
}

/* --- the turning -----------------------------------------------------------*/

static uint8_t turn, turn_step;         /* of a whole text */

static void turn_on(void)
{
    turn += turn_step;
    if (!turn || turn == 10)
        turn_step = -turn_step;
}

/* A new key: one that was not down at the last look. */
static uint8_t key_was;

static uint8_t new_key(void)
{
    uint8_t k = any_key();

    if (!k)
        key_was = 0;
    return k && !key_was;
}

/* --- the title -------------------------------------------------------------*/

static uint8_t walks[70];

/* The skater of the title, for the view. */
static void skater(uint8_t x, uint8_t y, uint8_t left, uint8_t step, uint8_t fast)
{
    const uint8_t *w = walks + 5 + (step << 1) + (fast ? 32 : 0);
    shot_t *s;

    shot_now ^= 1;
    s = shots + shot_now;
    memset(s, 0, sizeof *s);
    s->x = x;
    s->y = y;
    s->frame = w[0];
    s->dx = w[1];
    s->left = left;
}

/* Returns with the texts written, or before that with a key. */
static void title(void)
{
    uint8_t x = 0x22, y = 0x4F, left = 0, step = 0, there = 0, n, k, phase, wave, wave_step, skip, cy, cx, moves;
    uint16_t at;

    orig_copy(walks, WALKS, sizeof walks);
    screen(0);
    text_get(S_MAKER);
    text(text_x, 176, text_copy, 0, WHITE);
    logo(88, 130, GREEN);
    turn = 0;
    turn_step = 1;
    key_was = 1;
    for (;;) {
        if (new_key())
            break;
        turn_on();
        wave = turn;
        wave_step = turn_step;
        skip = there;
        at = S_CREDITS;
        for (n = 0; n != 7; ++n) {
            text_get(at);
            cx = text_x;
            cy = 127 - text_y;
            for (k = 0; text_copy[k]; ++k, cx += 8) {
                if (text_copy[k] != ' ' && cy >= y + 8 && (cy >= y + 16 || cx < x)) {
                    phase = wave;
                    if (skip) {
                        --skip;
                        phase = 0;
                    }
                    letter(text_copy[k], cx, text_y, phase, WHITE);
                }
                wave += wave_step;
                if (!wave || wave == 10)
                    wave_step = -wave_step;
            }
            at = after(at);
        }
        moves = 1;
        if (y < 0x10 && x >= 0x30) {
            ++there;
            if (x >= 0xC0) {
                moves = 0;
                if (there >= 100)
                    break;
            }
        }
        if (moves) {
            step = (step + 1) & 0x0F;
            skater(x, y, left, step, !left);
            x += left ? -6 : 4;
            if (x >= 0xC8) {
                x = 0xC8;
                left = 1;
            } else if (x < 0x10) {
                x = 0x10;
                left = 0;
            } else if (x >= 0xB8 || x < 0x20) {
                y = y < 2 ? 0 : y - 2;
            }
        } else {
            skater(0, 200, 0, 0, 0);
        }
        view(V_FIGURE, 0);
        wait_steps(3);
        view(V_SHOW, 0);
    }
    view(V_NO_FIGURE, 1);
}

/* --- the menus -------------------------------------------------------------*/

/* Lines of the original from `at`, all in one phase. The chosen one is white. */
static void lines(uint16_t at, uint8_t count, uint8_t chosen, uint8_t ink)
{
    uint8_t n;

    for (n = 0; n != count; ++n) {
        text_get(at);
        text(text_x, text_y, text_copy, turn, n == chosen ? WHITE : ink);
        at = after(at);
    }
}

/* At rest, a text turns over now and then. */
static void turns_at_times(void)
{
    static uint16_t chance = 0xACE1;

    chance = (chance >> 1) ^ (chance & 1 ? 0xB400 : 0);
    if (turn || !(chance & 0x3F))
        turn_on();
}

/* 512 steps with no key are its end, or a key that is no choice. */
static uint8_t menu(uint16_t at, uint8_t count, uint8_t chosen, uint8_t ink)
{
    uint16_t left;
    uint8_t k;

    screen(0);
    turn = 5;
    turn_step = 1;
    key_was = 1;
    for (left = 512; left; --left) {
        lines(at, count, chosen, ink);
        wait_steps(4);
        turns_at_times();
        if (!new_key())
            continue;
        k = digit_key();
        if (!k)
            break;
        if (k <= count) {
            chosen = k - 1;
            left = 512;
        }
    }
    return chosen;
}

/* --- the high scores -------------------------------------------------------*/

static void high(void)
{
    uint8_t n, k, y, wave[24], t = 0;
    uint16_t steps = 1536;
    char s[8];

    orig_copy(wave, WAVE, sizeof wave);
    screen(0);
    text_get(S_HIGH);
    text(text_x, 0, text_copy, 0, 0x90);
    for (n = 0; n != 10; ++n) {
        y = 16 + 11 * n;
        for (k = 0; k != 3; ++k)
            s[k] = high_names[n][k];
        s[3] = 0;
        text(0x4B & 0xF8, y, s, 2, 0x80);
        for (k = 0; k != 7; ++k)
            s[k] = high_scores[n][k] + '0';
        s[7] = 0;
        text(0x73 & 0xF8, y, s, 2, 0x80);
    }
    logo(88, 138, 8 + MAGENTA);
    key_was = 1;
    while (steps--) {
        wait_steps(1);
        ++t;
        for (n = 0; n != 16; ++n) {
            k = wave[((t >> 2) + n) & 0x0F];
            palette_put(PAL_L2, 0x80 + n, shade9(k, k & 0x40 ? 7 : 4));
            k = wave[8 + (((t >> 1) + n) & 7)];
            palette_put(PAL_L2, 0x90 + n, shade9(k, k & 0x40 ? 7 : 4));
        }
        if (new_key()) {
            front_result = 1;
            return;
        }
    }
}

/* --- the name of a level ---------------------------------------------------*/

/* A text that comes up, turns over, and stays: 40 steps of 2 frames. */
static void turning_text(uint8_t ink)
{
    uint8_t n;

    turn = 5;
    turn_step = 1;
    for (n = 40; n; --n) {
        text(text_x, text_y, text_copy, turn, ink);
        wait_steps(2);
        if (turn)
            turn_on();
    }
}

static void level_name(void)
{
    uint16_t at;

    orig_copy(&at, S_LEVELS + (level << 1), 2);
    screen(0);
    text_get(at);
    turning_text(CYAN);
    area_clear(0, text_y, 255, GLYPH_HIGH);
}

/* --- the end of a game -----------------------------------------------------*/

/* A tile of the level's pictures. */
static void tile(uint8_t code, uint8_t x, uint8_t y)
{
    static const uint16_t first[4] = { PIC_LEVEL1_T01, PIC_LEVEL2_T01, PIC_LEVEL3_T01, PIC_LEVEL4_T01 };
    pic_t p;
    const uint8_t *from;
    uint8_t *to, k, n;

    pic_get(first[level] + code - 1, &p);
    ZXN_WRITE_MMU1(p.page);
    from = AT(WIN_FROM + p.off);
    for (n = 16; n; --n, ++y) {
        to = line_at(x, y);
        for (k = 16; k; --k, ++from)
            *to++ = *from == PIC_TRANSPARENT ? 0 : *from;
    }
}

static void word(uint16_t at)
{
    text_get(at - 2);
}

static void score_draw(void)
{
    uint8_t n;

    for (n = 0; n != 7; ++n)
        letter(panel.score[player][n] + '0', 0x28 + (n << 3), 176, 0, WHITE);
}

/* The new letter of a name, from A to Z and round again. */
static uint8_t letter_choice(uint8_t x, uint8_t y, char c)
{
    uint8_t s, held = 1;

    for (;;) {
        letter(c, x, y, 0, WHITE);
        wait_steps(3);
        s = stick();
        if (s & STICK_UP) {
            if (++c > 'Z')
                c = 'A';
        } else if (s & STICK_DOWN) {
            if (--c < 'A')
                c = 'Z';
        } else if (s & STICK_FIRE) {
            if (!held)
                return c;
            continue;
        }
        if (!(s & STICK_FIRE))
            held = 0;
    }
}

static void name(void)
{
    uint8_t n, k, *mine = panel.score[player];

    for (n = 0; n != 10; ++n)
        if (memcmp(mine, high_scores[n], 6) > 0)
            break;
    if (n == 10)
        return;
    for (k = 9; k != n; --k) {
        memcpy(high_scores[k], high_scores[k - 1], 7);
        memcpy(high_names[k], high_names[k - 1], 3);
    }
    memcpy(high_scores[n], mine, 7);
    text_get(S_NAME);
    turning_text(GREEN);
    keys_up();
    for (k = 0; k != 3; ++k)
        high_names[n][k] = letter_choice(0x80 + (k << 4), text_y + 24, 'A');
}

static void bonus(void)
{
    uint8_t n, y, k;
    char s[4];

    screen(0);
    word(S_BONUS);
    text(0x70, 16, text_copy, 0, WHITE);
    word(S_SCORE);
    text(0x70, 176, text_copy, 0, WHITE);
    score_draw();
    s[1] = '0';
    s[2] = '0';
    s[3] = 0;
    for (n = 0; n != 7; ++n) {
        y = 16 + (n << 4);
        tile(panel.item[n], 0x28, y);
        k = panel.got[n] == TILE_CROSS ? 0 : 9 - n;
        s[0] = '0' + k;
        text(0x48, y + 1, s, 0, WHITE);
        wait_steps(20);
        for (; k; --k) {
            rules_ask(R_BONUS, 0);
            wait_steps(3);
            score_draw();
        }
    }
    name();
}

/* --- after a level ---------------------------------------------------------*/

static void next(void)
{
    uint8_t k;

    screen(1);
    turn = 5;
    turn_step = 1;
    key_was = 1;
    for (;;) {
        text_get(S_AGAIN);
        text(text_x, text_y, text_copy, turn, WHITE);
        text_get(S_NEXT);
        text(text_x, text_y, text_copy, turn, WHITE);
        wait_steps(3);
        turns_at_times();
        if (!new_key())
            continue;
        k = digit_key();
        if (k == 1 || k == 2)
            break;
    }
    text_get(S_AGAIN);
    text(text_x, text_y, text_copy, 0, k == 1 ? CYAN : WHITE);
    text_get(S_NEXT);
    text(text_x, text_y, text_copy, 0, k == 2 ? CYAN : WHITE);
    wait_steps(50);
    front_result = k;
}

void *front_entry(void *v)
{
    front_result = 0;
    switch ((uint8_t)(uint16_t)v) {
    case F_START:
        start();
        break;
    case F_TITLE:
        title();
        break;
    case F_CONTROLS:
        controls = menu(S_CONTROLS, 4, controls, CYAN);
        break;
    case F_PLAYERS:
        two_players = menu(S_PLAYERS, 2, two_players, YELLOW);
        break;
    case F_HIGH:
        high();
        break;
    case F_LEVEL:
        level_name();
        break;
    case F_BONUS:
        bonus();
        break;
    case F_NEXT:
        next();
        break;
    }
    return 0;
}
