/* The way into the banks, and what they share. */
#include <stdint.h>

#include "mem/mem.h"
#include "game/game.h"

shot_t shots[2];
panel_t panel;
ask_t ask;
uint8_t front_what = 0xFF;
uint8_t shot_now, view_n, front_n, front_result, player, two_players, level;
uint16_t text_at;
uint8_t text_colour;
char text_copy[24];
uint8_t high_names[10][3];
uint8_t high_scores[10][7];

uint8_t rules_ask(uint8_t what, uint8_t b)
{
    ask.what = what;
    ask.b = b;
    sp_far16_ptr(rules_entry, &ask, SP_BANK16(BANK_RULES));
    return ask.end;
}

void view(uint8_t what, uint8_t n)
{
    view_n = n;
    sp_far16_ptr(view_entry, (void *)(uint16_t)what, SP_BANK16(BANK_VIEW));
}

uint8_t front(uint8_t what, uint8_t n)
{
    front_n = n;
    front_what = what;
    sp_far16_ptr(front_entry, (void *)(uint16_t)what, SP_BANK16(BANK_FRONT));
    front_what = 0xFF;
    return front_result;
}
