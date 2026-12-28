# The original

What is in the tape file, where, and how the game behaves. The engine follows this page. Addresses are those of the running original. `tools/map/map.json` has every item with its place in the file, and `tools/map/check.py` decodes them all.

The file is `SKATECRZ.TAP`, 75315 bytes, CRC32 7C66769C. It is the second part of Skate Crazy, the championship. The first part, the car park, is another program on the other side of the cassette, and it is not in this file.

## The tape

A BASIC program of one line puts a loader at 0xF843 and starts it. The loader uses the ROM's speed, and tells the blocks apart by their flag byte. Nothing is packed or changed.

| Block | Flag | In the file | Address | Length |
|---|---|---|---|---|
| loading screen | 0x0A | 551 | 0x4000 | 6912 |
| letters | 0x0F | 7467 | 0x6270 | 752 |
| skater, coins, smoke, logo | 0x10 | 8223 | 0xD600 | 6144 |
| program and tables | 0x11 | 14371 | 0x7300 | 19200 |
| sound | 0x12 | 33575 | 0xF100 | 999 |
| level 1: pictures, map | 0x14, 0x1E | 34578, 39958 | 0xBF00, 0x6600 | 5376, 3072 |
| level 2 | 0x15, 0x1F | 43034, 48414 | the same | the same |
| level 3 | 0x16, 0x20 | 51490, 56870 | the same | the same |
| level 4 | 0x17, 0x21 | 59946, 65326 | the same | the same |
| ending | 0x0B | 68402 | 0x4000 | 6912 |

The game starts at 0x7300. The levels are roadworks, underground, shops and park.

## Pictures

A set of pictures starts with their number. At its byte 4 there is an offset from the start of the set for each picture, 2 bytes, and in sets with colours a second offset, to the colours. A picture has 4 bytes before its pixels: bytes a row, rows, the place of its last pixel, and how far it is shifted now (the original shifts pictures in place). Colours have the size in cells, 2 bytes, then the attributes.

| Set | Colours | What |
|---|---|---|
| 0x6270 | no | letters A to Z and digits, 8 x 14, and small digits, 8 x 8, each kind in one picture |
| 0xD600 | no | the skater, coins, stars, smoke, the logo |
| 0xBF00 | no | things that fall, 24 x 24. Picture n + 1 is the mask of n |
| 0xC200 | yes | things that stand in the map and move, 16 x 16 |
| 0xC500 | yes | tiles, 16 x 16 |

The skater: 0, 2, 4, 6, 7 skate, 8 and 9 trip, 0x20, 0x0A, 0x0E, 0x1F spin, 0x0B hops, 0x0C falls, 0x0D sits, 0x0F ducks, 0x10 throws. To the left, a frame is a mirror picture.

The bytes in no item are the original's variables, gaps, code that nothing calls, and what was in memory after the end of a block.

## The map of a level

0x6600 has the first height of each thing. The course starts at 0x6700. It is columns from left to right, and each column is codes from the ground up. The play area is 224 x 112 pixels, 14 x 7 blocks.

| Code | What it is |
|---|---|
| 0x00 | air |
| 0x01 to 0x4F | a tile. With bit 7 set, somebody has taken it |
| 0x50 to 0x7E | thing n - 0x50, from the table at 0x7CFD |
| 0xD0 to 0xD9 | while its column is the first in view, fall n - 0xD0 is on. 6 and more: the end of the course |
| 0xFE | the end |
| 0xFF | a new height, 4 bytes: the height less 1 in the low half of the second byte |

A place in the course is the offset of its column from 0x6704, twice, and 1 more for a half block.

**Behaviour.** 0x7303 has a byte for each tile, 0x7357 one for each kind of thing. Bit 7: the tile is in front of the skater. The rest:

| | |
|---|---|
| below 0x10 | its pixels are ground |
| 0x01 | the skater trips over it |
| 0x02, 0x22 | water: he sinks when both skates are in it |
| 0x03 | a bush: the speed goes down to 8 |
| 0x04 | a spring |
| 0x09, 0x0A | the ends of a seesaw. The end that is up goes down, tiles 0x33 to 0x36 |
| 0x10, 0x11 | to take while ducking: 100 and 500 points |
| 0x12 | a balloon: 1000 points |
| 0x17, 0x7F | nothing |
| 0x23 | a fountain: the end of the life |

## A pass

The original does all its work in a pass and then shows one picture. With its own speed a pass takes 5 to 7 frames, 6 on average, and the engine takes 6. All rates here are for a pass.

The order: the clock, the stick, the scroll, the falls, the things of the map, the bodies, the skater on the ground, the picture, the coins.

**The clock** has minutes, seconds, and tenths, and each pass is a tenth. It stands still while the skater appears or falls. At 10 minutes the game is over for the player.

**Speed.** x has 8 more bits for parts of a pixel. A pass moves it by speed * 32 + 128 of 256 parts, and not at all at speed 0. The speed goes to 0x3C. A push adds 7. A push against the way takes 12, and from below 12 the skate turns round with 7. A new direction on the ground starts at 0. Each pass on the ground takes 1.

**Slopes.** The game looks for the ground 3 pixels left and right of the skater. With a difference d from 3 to 15 the slope gives d / 4 + 9 down the hill, and takes as much up the hill. A stop there turns the skate round with that speed.

**The scroll.** At x = 128 the course starts to scroll by 8 pixels a pass, with the skater, until he is left of 64. The last step moves him only. 10 half blocks give 10 points.

**The ground.** From 16 pixels above his feet the game looks down for set pixels. It does not test the pixel of the column. It tests, in the byte of that column, the bits that are set in the tile's own number. Up to 11 pixels below him he drops at once, from 12 on he falls 4, 7, then 12 pixels a pass. Up to 13 pixels above, he steps up. More is a wall. 4 pixels over his head are tested too.

**Against a wall or with the head** he goes back: a ring has the last 30 places, and each pass takes one, until he stands or falls. When all 30 are used, the original waits for keys and does the same again. The engine ends the life there.

**Ways through the air.** 0x9B9C has the length of each, 0x9BA3 the address of its steps. From half of it on he can land.

| | |
|---|---|
| 0 | off after a crash |
| 1 | trips |
| 2 | a fountain |
| 4 | a shock |
| 5 | a spring |
| 6 | sinks |

2, 4 and 6 end the life. A landing on anything but ground, air or 0x17 is another trip with speed 0x1F, head over heels.

**A hop** has the steps at 0xA3E7, for as long as he does not land. A hop asked for late in a hop comes on landing.

**A spin.** In a jump from a spring, turns of the stick make him spin: up to right, right to down, down to left, left to up, with the first direction still down. The original looks for 12 ms in each pass. A spin has 4 pictures and gives 10 points at its end.

**Ducking** for things to take. Up again with something solid over the head is a shock.

**Cans.** Tile 0x05 gives 10, the most is 50. A can flies 16 pixels a pass to the right or 8 to the left, by the steps at 0x933E. A hit gives 100 points. The parts of a beam stand it.

**Things of the map** have 8 bytes at 0x7CFD: kind, animation, move, count, flags, first kind, height. An animation is a list at 0x7368 of what to add to the kind. A move has a step, a length, and whether it goes back or starts again. When the workman's arm comes to kind 0x0C, he throws a ball. A ball pushes the skater back with speed 0x3C, and the tenth since the last scroll is a shock.

**Falls** have 4 bytes at 0x88AB: a mask for the random number, a wait, the first speed and the picture, how many and where. They fall 4 pixels a pass, lie on solid tiles, and leave with the scroll. A body that moves is a shock.

**Points.** The place of the coin and of the digits is also the place of the next look at the course. So a balloon can count twice, or not at all. An extra life comes at each 10000, one a pass at most.

**Random numbers.** An address from 0x0C00 to 0x13FF in the ROM goes on by 0x0103 each time, and the byte there is the number.

**A life** starts 5 half blocks after the place where the last one ended, at the first solid ground from the left that has room. There are 3 lives.

## The end of a game

Each item of the column at the right that the player has gives points: 900 for the first, down to 300 for the seventh. Then comes a place in the high scores, by the first 6 digits, with 3 letters. A tie goes below.

After a level there is a menu: play again, next level, and the car park, which loads the other program. After the last level and the car park the ending shows. The engine has no car park, so its line is not in the menu, as in the original when the car park is done, and the ending comes after level 4.

## Keys

| | Left | Right | Up | Down | Fire |
|---|---|---|---|---|---|
| 1 Sinclair | 6 | 7 | 9 | 8 | 0 |
| 2 Kempston | joystick | | | | |
| 3 Protek | 5 | 8 | 8 | 6 | 0 |
| 4 keyboard | H J K | L | 1 Q | A Z | B N M SPACE |

With Protek, 8 is right and up: the original reads the wrong key for up. P is the pause, Q ends the game. E, T, U and O together end the level.

## Sound

On a 128K the game has a player for the AY in bank 7, at 0xF23C on the tape. The streams of 8 sounds are at 0xF3B0. `src/game/sound.c` has the format. A new sound stops the one that plays. The sound of an extra life has no stream: the original plays the bytes of the ROM from 0x2C70. There is no music.
