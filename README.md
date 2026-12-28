# Skate Crazy Enhancer

An enhancer for the ZX Spectrum Next of the Spectrum game Skate Crazy, by Gremlin Graphics, with 256-colour pictures, backdrops, and scrolling at 50 pictures a second. The game plays as the original does. It is the championship, the second part of Skate Crazy. The first part, the car park, is another program and is not in this one. Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

<img src="docs/screenshots/shops.png" width="256" height="192" alt="Crates fall in the shops"> <img src="docs/screenshots/roadworks.png" width="256" height="192" alt="The skater above a workman in the roadworks"> <img src="docs/screenshots/park.png" width="256" height="192" alt="A balloon gives 1000 points beside the slide in the park">

## Get the game

The game is on SPUN, the Next's package manager: [Skate Crazy Enhancer](https://spun.nextbestnetwork.com/catalogue/zw6wzo). On a Next with SPUN:

```
.spun get zw6wzo
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/zw6wzo/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/skate_crazy](https://www.stalepixels.com/dev/spooge/skate_crazy/).

## Start it

Open `SkateCrazy.nex` in the NextZXOS Browser. The first run downloads the original tape image through the Next's WiFi and saves it as `SKATECRZ.TAP`, beside the NEX. Later runs need no network. You can also put the file there yourself. The program checks its size and its CRC32 at each start, and never writes over a file that is on the card.

## How to play

Skate to the end of each course before 10 minutes are over: roadworks, underground, shops, park. Take the 7 things of the column at the right on the way, for points at the end.

| Controls | Left | Right | Up | Down | Fire |
|---|---|---|---|---|---|
| 1 Sinclair | 6 | 7 | 9 | 8 | 0 |
| 2 Kempston | joystick | | | | |
| 3 Protek | 5 | 8 | 8 | 6 | 0 |
| 4 Keyboard | H, J or K | L | 1 or Q | A or Z | B, N, M or SPACE |

- Up hops.
- Down ducks. Things to take are for a skater that ducks.
- Fire throws a can. Cans stop what falls on you.
- On a spring, turn the stick in the air to spin: up, right, down, left. Each spin is 10 points.
- Balloons are 1000 points. Each 10000 points are a life.

In the menus, a number chooses, and any other key goes on. P is the pause, and Q ends the game.

## Build

You need Docker, with the image `z88dk/z88dk:latest`, git and Python 3.9 or later. After a clone, get the framework:

```
git submodule update --init
```

`make` builds `build/debug/SkateCrazy.nex` and `make release` builds `build/release/SkateCrazy.nex`. The build does not need the original tape image. The tools for the pictures do, in `original/`, and they need Pillow. [AGENTS.md](AGENTS.md) describes the code, and [docs/map.md](docs/map.md) the original.

Nothing of the original is in this repository or in the NEX. The original belongs to its owners.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
