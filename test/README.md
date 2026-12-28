# Tests

They need the player's file, and find it and the rest through variables of the shell:

| Variable | What |
|---|---|
| `ORIGINAL` | the path of `SKATECRZ.TAP` |
| `PYTHON` | a Python with SkoolKit |
| `PINESY_HARNESS` | the folder of pinesy-harness, for the tests on the Next |
| `PINESY_HARNESS_IMAGES` | a folder for the copies of the SD card |
| `SKATE_BUILD` | `release`, or `debug` |

## test/rules: the rules beside the original

The original runs on a simulated 128K Spectrum, and the rules as a library of this computer. Both get the same sticks, and after each pass their states must be the same.

- `many.sh SEEDS PASSES`: all levels. `PLACE=n` starts each life at another place of the course.
- `rules.py LEVEL SEED PASSES`: one run. `TRACE=1` prints each pass.
- `dots.py LEVEL SEED PASS`: what the skater of the original sees in one pass, beside the rules.

## test/next: the program on the Next

It starts from NextZXOS in Pinesy. A plan is a Lua file that presses keys and reads variables by their names in the link map.

- `next.py PLAN ...` runs plans:
  - `levels`: from level to level to the ending
  - `flow`: three lives, the bonus, a name in the high scores
  - `two`: the turns of two players
  - `keys`: pause, spins, quit
  - `turns`: how long the program looks for a turn of the stick
  - `sprites`: the number of sprites, and lines that have too many
  - `time`: pictures and lost frames, and the speed of the rules
  - `first`, `look`: pictures of the screens, and of a place
- `same.py LEVEL:SEED ...`: the rules in the program beside the same rules on this computer
- `sound.py`: what goes to the AY, beside the original's own player

`SKATE_LEVEL` (0 to 3) and `SKATE_PLACE` (half blocks) choose where `time`, `sprites` and `look` play. `SKATE_60=1` sets 60 Hz for `time`.
