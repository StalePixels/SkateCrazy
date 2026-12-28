/* The game's 8K pages and 16K banks. src/spooge.h has those of the start-up, and
 * tools/map/tables.py gives out the pages of the original's data and of the
 * finished pictures:
 *
 * 48 to 50  region main        the original's tables, 0x7300 to 0xBDFF
 * 51        region figures     the skater, the coins, the logo
 * 52        regions font, icons
 * 53        region sound
 * 54        region set1 to set4, or ending
 * 55        region map1 to map4
 * 56, 57    pictures of font, icons
 * 58 to 61  pictures of figures
 * 62 to 67  pictures of the level, or of the ending
 *
 * What is in neither list is free. */
#ifndef PAGES_H
#define PAGES_H

#define BANK_RULES      16      /* pages 32, 33 */
#define BANK_VIEW       17      /* pages 34, 35 */
#define BANK_FRONT      18      /* pages 36, 37 */
#define BANK_SCENES     19      /* pages 38, 39: the backdrops (tools/art/scenes.py) */
#define PAGE_SCENES     38

#define PAGE_TILES      14      /* the tilemap's definitions, in bank 7 */
#define PAGE_L2         18      /* 18 to 23 */
#define PAGE_SKATER     70      /* 70, 71: the skater's frames as 4-bit patterns */

#define PAGE_COURSE     72      /* the map and the pixels of the ground (src/rules/inside.h) */

/* The places where other pages come in, 8K each. The program needs no ROM while
 * it plays. rom_back() puts it there again for a load. */
#define WIN_TO          0x0000
#define WIN_FROM        0x2000

/* An address as a pointer. sdcc knows a constant one as null, and warns. */
#define AT(address)     ((uint8_t *)(uint16_t)(address))

#endif
