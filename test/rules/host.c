/* The rules on this computer, for the comparison in rules.py. */
#include <string.h>
#include "inside.h"

uint8_t original[65536];
uint8_t rom[16384];
uint8_t map[MAP_SIZE], tile_bits[TILES][32], thing_bits[THING_KINDS][32], body_bits[BODY_KINDS][72];
stack_t stack[16][COLUMN_MAX];
uint8_t cells[CELLS + 2 * CELL_EDGE];

void orig_copy(void *to, uint16_t at, uint16_t length) { memcpy(to, original + at, length); }
uint8_t rom_byte(uint16_t at) { return rom[at]; }
int size_of(int what) { return what == 0 ? sizeof(player_t) : what == 1 ? sizeof(thing_t) : sizeof(body_t); }
