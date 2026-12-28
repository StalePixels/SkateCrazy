#!/usr/bin/env python3
"""Paints the pictures of the game over the original's shapes, and writes the PNGs
in art/. It reads the shapes from the player's own tape file, so it holds none.

usage: tools/art/paint.py [GROUP ...]   font icons figures screens level1 to level4

Each pixel has the colour that the Spectrum gives it. A table below says which
ramp a colour is in each tile. The light is from the top left: an edge to it is
lighter, an edge away from it is darker. Black that is joined to the outside is
air, other black is the darkest tone of what is around it."""
import os
import sys

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, '../map'))
from PIL import Image  # noqa: E402
import palette as P  # noqa: E402
from palette import (GREY, BRICK, WOOD, GOLD, GREEN, BLUE, WATER, PINK, SAND, SKIN, STEEL, RED, FONT, LOGO, SLATE,  # noqa: E402
                     MAUVE, CLEAR)
from original import BODIES, FIGURES, FONT as FONT_AT, ROOT, THINGS, TILES, Memory, entries  # noqa: E402
import tables  # noqa: E402

AIR = -1
RAMP_OF = {1: BLUE, 2: RED, 3: PINK, 4: GREEN, 5: WATER, 6: GOLD, 7: STEEL}


def bits(m, a, wide, high):
    return [[m[a + y*wide + (x >> 3)] >> (7 - (x & 7)) & 1 for x in range(wide*8)] for y in range(high)]


def coloured(m, entry):
    """The Spectrum colour of each pixel, 0 to 7."""
    head, a, wide, high, c = entry
    b = bits(m, a, wide, high)
    out = []
    for y in range(high):
        row = []
        for x in range(wide*8):
            v = m[c + 2 + (y >> 3)*m[c] + (x >> 3)] if (x >> 3) < m[c] and (y >> 3) < m[c + 1] else 7
            row.append(v & 7 if b[y][x] else v >> 3 & 7)
        out.append(row)
    return out


def outside(p, closed=''):
    """Black joined to an edge of the picture is air. `closed` names edges that do
    not count: t, b, l, r."""
    h, w = len(p), len(p[0])
    todo = []
    for x in range(w):
        if 't' not in closed: todo.append((x, 0))
        if 'b' not in closed: todo.append((x, h - 1))
    for y in range(h):
        if 'l' not in closed: todo.append((0, y))
        if 'r' not in closed: todo.append((w - 1, y))
    air = [[False]*w for _ in p]
    while todo:
        x, y = todo.pop()
        if 0 <= x < w and 0 <= y < h and not air[y][x] and p[y][x] == 0:
            air[y][x] = True
            todo += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
    return air


def lit(p, air, x, y, base=4):
    """The tone of a pixel, 0 to 7, from what is next to it."""
    h, w = len(p), len(p[0])
    dark = lambda i, j: 0 <= i < w and 0 <= j < h and (p[j][i] != p[y][x])
    t = base
    if dark(x, y - 1): t += 2
    elif dark(x - 1, y): t += 1
    if dark(x, y + 1): t -= 2
    elif dark(x + 1, y): t -= 1
    return max(2, min(7, t))


class Tile:
    """What a tile is made of.
    ramps: {Spectrum colour: ramp, or (ramp, tone) for one flat tone}
    closed: the edges where black is not air. solid: no black is air. holes: all of it is
    base: the tone of a flat place. dark: (ramp, tone) of the black inside
    more: a function that paints over the result"""
    def __init__(self, ramps=None, closed='', base=4, dark=None, solid=False, holes=False, more=None):
        self.holes = holes
        self.ramps = ramps or {}
        self.closed, self.base, self.dark, self.solid, self.more = closed, base, dark, solid, more


def paint(p, t):
    h, w = len(p), len(p[0])
    air = [[t.holes]*w for _ in p] if t.solid or t.holes else outside(p, t.closed)
    count = {}
    for row in p:
        for c in row:
            if c: count[c] = count.get(c, 0) + 1
    most = max(count, key=count.get) if count else 7
    ramp = lambda c: t.ramps.get(c, RAMP_OF[c])
    first = ramp(most) if not isinstance(ramp(most), tuple) else ramp(most)[0]
    dark = t.dark or (first, 1 if first not in (GREY, STEEL) else 1)
    out = []
    for y in range(h):
        row = []
        for x in range(w):
            c = p[y][x]
            if c == 0:
                row.append(CLEAR if air[y][x] else dark[0]*8 + dark[1])
                continue
            r = ramp(c)
            row.append(r[0]*8 + r[1] if isinstance(r, tuple) else r*8 + lit(p, air, x, y, t.base))
        out.append(row)
    if t.more:
        t.more(out, p, air)
    return out


# --- special surfaces --------------------------------------------------------

def bricks(ramp):
    """A course of bricks: the upper row of a brick is light, the lower dark, and
    some bricks are a tone apart."""
    def more(out, p, air):
        for y in range(16):
            for x in range(16):
                if p[y][x] in (p[1][3], p[2][3]) and out[y][x] != CLEAR and out[y][x] % 8 > 1:
                    n = (y // 4)*3 + ((x + (y // 4 & 1)*4) // 8)
                    out[y][x] = ramp*8 + min(6, max(2, out[y][x] % 8 + (0, -1, 0, 1, 0, -1, 1, 0, -1, 0, 1, 0)[n % 12]))
    return more


def water(ramp):
    def more(out, p, air):
        for y in range(16):
            for x in range(16):
                if out[y][x] == CLEAR: continue
                t = 4 if y < 6 else 3
                if (x + y*5 + (y >> 2)*7) % 16 < 4 and y % 4 == 1: t = 6
                elif (x + y*3) % 16 < 5 and y % 4 == 3: t -= 1
                out[y][x] = ramp*8 + t
    return more


def heap(ramp):
    """A heap of loose ground: the edge to the air is light, and it gets darker in
    steps below it. The stones stay."""
    def more(out, p, air):
        for x in range(16):
            depth = 99 if p[0][x] else 0
            for y in range(16):
                if p[y][x] == 0 and air[y][x]:
                    depth = 0
                    continue
                if p[y][x] == 0:
                    out[y][x] = ramp*8 + 2
                    continue
                t = 7 if depth == 0 else 6 if depth < 2 else 5 if depth < 5 else 4
                if p[(y - 1) % 16][x] == 0 and depth > 2: t = 5
                if p[(y + 1) % 16][x] == 0 and y < 15 and not air[y + 1][x]: t = 3
                out[y][x] = ramp*8 + t
                depth += 1
    return more


def leaves(ramp=GREEN, closed=False):
    """Bushes: the dots of the original are leaves in the light, the holes between
    them leaves in the shade."""
    def more(out, p, air):
        for y in range(16):
            for x in range(16):
                c = p[y][x]
                if out[y][x] == CLEAR or c not in (0, 4): continue
                up = y == 0 and closed or y and out[y - 1][x] == CLEAR
                if c == 4: out[y][x] = ramp*8 + (6 if up or (x*7 + y*3) % 11 == 0 else 5 if y < 6 else 4 if y < 12 else 3)
                else: out[y][x] = ramp*8 + (2 if y < 8 else 1)
    return more


def rows(parts):
    """The ramp by row: [(first row, ramp)]"""
    def more(out, p, air):
        for y in range(16):
            r = [r for a, r in parts if y >= a][-1]
            for x in range(16):
                if out[y][x] != CLEAR and p[y][x]:
                    out[y][x] = r*8 + out[y][x] % 8
    return more


def both(*f):
    def more(out, p, air):
        for g in f: g(out, p, air)
    return more


# --- the tiles ---------------------------------------------------------------

WHITE_GREY = {7: GREY}
SIGN = Tile({6: GOLD}, solid=True, base=5, dark=(GREY, 0))
PIPE = Tile({6: GOLD}, base=4)
HEDGE = Tile({4: GREEN}, solid=True, more=leaves())
SHARED = {
    0x03: Tile({7: STEEL}), 0x04: Tile({2: RED}), 0x05: Tile({7: STEEL}, base=5), 0x06: Tile({7: STEEL}, base=5),
    0x0C: Tile({4: GREEN}, closed='b', more=leaves()), 0x0D: Tile({4: GREEN, 2: WOOD}, more=leaves()),
    0x12: Tile({4: GREEN}, base=4), 0x13: Tile({4: GREEN}, base=4),
    0x14: Tile({7: GREY, 6: GOLD}), 0x16: Tile({6: WOOD}, solid=True, base=5),
    0x17: Tile({2: STEEL, 3: STEEL}), 0x18: Tile({5: WATER}, solid=True, more=water(WATER)),
    0x1E: Tile({2: BRICK}, dark=(BRICK, 1)), 0x1F: Tile({2: BRICK}, dark=(BRICK, 1)),
    0x20: HEDGE, 0x21: Tile({4: GREEN}, closed='lrb', more=leaves()), 0x22: Tile({4: GREEN}, closed='lrb', more=leaves()),
    0x23: Tile({3: PINK}, base=5), 0x24: Tile({3: PINK}, base=5), 0x25: Tile({3: PINK}, base=5),
    0x26: Tile({7: GREY, 4: GREEN}), 0x27: Tile({6: WOOD}, solid=True, base=4),
    0x28: SIGN, 0x29: SIGN, 0x2A: Tile({2: RED, 7: (GREY, 7)}, solid=True), 0x2B: Tile({2: RED, 7: (GREY, 7)}, solid=True),
    0x2C: Tile({2: (RED, 4), 7: (GREY, 7)}, solid=True), 0x2D: Tile({2: (RED, 4), 7: (GREY, 7)}, solid=True),
    0x2E: Tile({4: GREEN, 2: WOOD}, more=leaves()), 0x2F: Tile({7: GREY, 5: STEEL}),
    0x30: Tile({7: SKIN}, base=5), 0x37: Tile({7: SKIN}, base=5), 0x4A: Tile({7: SKIN}, base=5),
    0x31: Tile({3: STEEL}, base=5), 0x32: Tile({2: RED}), 0x38: Tile({5: STEEL}),
    0x33: Tile({7: WOOD}, base=5), 0x34: Tile({7: WOOD}, base=5), 0x35: Tile({7: WOOD}, base=5), 0x36: Tile({7: WOOD}, base=5),
    0x39: Tile({2: BRICK}), 0x3A: PIPE, 0x3B: PIPE, 0x3C: PIPE, 0x3D: PIPE, 0x3E: PIPE, 0x3F: PIPE,
    0x40: PIPE, 0x41: PIPE, 0x42: Tile({6: GOLD}, holes=True), 0x43: Tile({7: GREEN}, base=6),
    0x44: Tile({5: STEEL, 6: GOLD}), 0x45: Tile({5: STEEL, 6: GOLD}),
    0x46: Tile({1: BLUE, 7: (GREY, 7)}, dark=(BLUE, 1), base=4), 0x47: Tile({1: BLUE, 7: GREY}, dark=(BLUE, 1)),
    0x48: Tile({7: GREY}), 0x49: Tile({7: GREY}), 0x4B: Tile({4: GREEN}, base=5), 0x4C: Tile({6: GOLD}, base=5),
    0x4D: Tile({6: GOLD}, base=5), 0x4E: Tile({5: WATER}), 0x4F: Tile({7: SKIN}, base=5),
}
SAND_HEAP = {i: Tile({7: SAND}, more=heap(SAND)) for i in (7, 8, 9, 10, 11, 0x19, 0x1A, 0x1B, 0x1C, 0x1D)}
STAIR = Tile({7: STEEL}, base=5, dark=(STEEL, 1))
STONE = Tile({7: GREY}, solid=True, base=4, dark=(GREY, 1))
stone = lambda closed: Tile({7: GREY}, closed=closed, base=4, dark=(GREY, 1))
RAIL = Tile({7: STEEL, 5: STEEL}, base=5)
SPECIAL = {
    1: {**SAND_HEAP,
        0x01: Tile({2: BRICK, 7: (BRICK, 1)}, solid=True, more=bricks(BRICK)), 0x02: Tile({6: WOOD}, base=5),
        0x0E: Tile({4: GREEN}, solid=True), 0x0F: Tile({4: GREEN}, solid=True), 0x10: Tile({4: GREEN}, solid=True),
        0x11: Tile({4: GREEN}), 0x15: Tile({2: RED, 7: (GREY, 7), 6: GOLD}, base=5)},
    2: {0x01: Tile({6: SAND}, solid=True, base=3), 0x02: Tile({2: RED, 3: SKIN}), 0x07: STAIR, 0x08: STAIR, 0x09: STAIR,
        0x0A: Tile({6: GREY}, solid=True, base=4, more=rows([(0, GOLD), (4, STEEL)])),
        0x0B: Tile({5: WATER, 7: GREY}, solid=True, dark=(STEEL, 1)), 0x0C: Tile({2: RED}), 0x0D: Tile({2: RED}),
        0x0E: Tile({2: RED}, solid=True, dark=(GREY, 7)), 0x0F: Tile({2: RED}, solid=True, dark=(GREY, 7)),
        0x10: Tile({5: (BLUE, 4), 7: (GREY, 7)}, dark=(BLUE, 1)), 0x11: Tile({5: (BLUE, 4), 7: (GREY, 7)}, dark=(BLUE, 1)),
        0x14: stone('br'), 0x15: STONE, 0x16: stone('bl'), 0x40: STONE, 0x41: Tile({7: GREY, 4: GREEN}, solid=True, dark=(GREY, 1)),
        0x42: stone('bl'),
        0x18: Tile({4: GREEN}, solid=True, more=water(GREEN)), 0x19: Tile({5: SLATE}, solid=True, base=4, dark=(SLATE, 1)),
        0x1A: RAIL, 0x1B: RAIL, 0x1C: RAIL,
        0x1D: Tile({5: SLATE, 1: (SLATE, 1)}, solid=True, more=bricks(SLATE)), 0x1E: Tile({6: GOLD}, dark=(GREY, 1)),
        0x1F: Tile({2: BRICK}, dark=(BRICK, 1)), 0x20: Tile({2: BRICK}, dark=(BRICK, 1)), 0x21: HEDGE,
        0x2A: Tile({6: GOLD, 7: STEEL}, base=5, dark=(GREY, 0)), 0x2B: Tile({6: GOLD, 7: STEEL}, base=5, dark=(GREY, 0)),
        0x2F: Tile({7: GREY}), 0x33: RAIL, 0x34: RAIL, 0x35: RAIL, 0x36: RAIL,
        0x3A: Tile({7: GREY, 4: GREEN}), 0x3B: Tile({5: WATER, 7: GREY}),
        0x3C: Tile({6: BRICK}, base=5), 0x3D: Tile({6: BRICK, 4: GREEN}, base=5), 0x3E: Tile({6: BRICK, 4: GREEN}, base=5),
        0x3F: Tile({6: BRICK, 4: GREEN}, base=5)},
    3: {0x01: Tile({7: SLATE, 1: (SLATE, 1)}, solid=True, base=5, more=bricks(SLATE)),
        0x02: Tile({5: WATER, 7: GREY}, solid=True, dark=(STEEL, 1)), 0x07: STAIR, 0x08: STAIR, 0x09: STAIR, 0x0A: STAIR, 0x0B: STAIR,
        0x0E: Tile({4: GREEN}), 0x0F: Tile({4: GREEN}), 0x10: Tile({4: GREEN}), 0x11: Tile({4: GREEN}),
        0x12: Tile({6: SKIN}, base=5), 0x15: Tile({7: (GREY, 6), 2: RED}, dark=(RED, 0)), 0x1C: Tile({7: (GREY, 6), 2: RED}, dark=(RED, 0)),
        0x1D: Tile({7: (GREY, 6), 2: RED}, dark=(RED, 0)), 0x19: RAIL, 0x1A: RAIL, 0x1B: RAIL,
        0x2A: SIGN, 0x2B: SIGN, 0x3A: Tile({6: WOOD}, solid=True, base=5), 0x3B: Tile({5: STEEL, 7: STEEL}, base=5),
        0x3C: Tile({5: STEEL, 2: RED}, base=5), 0x3D: Tile({7: MAUVE, 3: (MAUVE, 1)}, solid=True, base=5, more=bricks(MAUVE)),
        0x3E: Tile({4: GREEN, 1: (GREEN, 0)}, solid=True, base=3, more=bricks(GREEN)),
        0x34: Tile({7: WOOD, 2: RED}, base=5), 0x35: Tile({7: WOOD, 2: RED}, base=5)},
    4: {**SAND_HEAP,
        0x01: Tile({2: BRICK}, solid=True, more=bricks(BRICK)), 0x02: Tile({6: GOLD}, base=5),
        0x0E: Tile({4: GREEN}, more=leaves()), 0x0F: Tile({4: GREEN}, more=leaves()), 0x10: Tile({4: GREEN}, more=leaves()),
        0x11: Tile({4: GREEN}, more=leaves()), 0x12: Tile({4: GREEN}, more=leaves()), 0x13: Tile({2: WOOD}),
        0x15: Tile({2: WOOD}, base=5), 0x16: Tile({2: WOOD}, base=5), 0x27: Tile({2: WOOD}, base=5),
        0x2A: Tile({2: WOOD}, base=5), 0x2B: Tile({2: WOOD}, base=5), 0x2C: Tile({2: WOOD}, base=5),
        0x2D: Tile({6: GOLD, 2: RED}, solid=True), 0x33: STAIR, 0x34: STAIR, 0x35: STAIR, 0x36: STAIR,
        0x3A: Tile({6: GOLD, 7: WOOD}, base=5, dark=(GREY, 0)), 0x3B: Tile({6: SAND}, base=5), 0x3C: STAIR,
        0x3D: Tile({6: GOLD, 2: RED}), 0x3E: STAIR, 0x3F: STAIR, 0x40: STAIR, 0x41: STAIR,
        0x42: Tile({7: STEEL, 6: GOLD}, base=5, dark=(STEEL, 1)), 0x48: STAIR, 0x49: Tile({6: GOLD}, base=5),
        0x51: Tile({5: WATER}, solid=True, more=water(WATER))},
}


def tile_of(level, code):
    return SPECIAL[level].get(code) or SHARED.get(code) or Tile()


# --- sprites -----------------------------------------------------------------
# For a sprite, {Spectrum colour: (dark, middle, light)} are places in one set.

def paint_set(p, set_, ramps, dark=0, closed='', solid=False, base=4):
    air = [[False]*len(p[0]) for _ in p] if solid else outside(p, closed)
    out = []
    for y, row in enumerate(p):
        line = []
        for x, c in enumerate(row):
            if c == 0:
                line.append(CLEAR if air[y][x] else set_*16 + dark)
            else:
                t = lit(p, air, x, y, base)
                r = ramps.get(c) or next(iter(ramps.values()))
                line.append(set_*16 + r[min(len(r) - 1, (t - 2)*len(r)//6)])
        out.append(line)
    return out


S = P
THING_PAINT = {
    'lamp': (S.THINGS_A, {7: (15, 9, 9), 6: (11, 10), 2: (12, 13)}), 'bubble': (S.THINGS_A, {5: (6, 7, 8, 9), 4: (6, 7, 8)}),
    'wave': (S.THINGS_B, {5: (10, 10, 9, 9)}),
    'face': (S.THINGS_A, {7: (2, 4, 5)}), 'splash': (S.THINGS_A, {5: (7, 8, 9)}), 'hand': (S.THINGS_A, {7: (2, 4, 5)}),
    'green': (S.THINGS_B, {4: (1, 2, 4, 5)}), 'pink': (S.THINGS_B, {3: (6, 7, 8)}), 'slime': (S.THINGS_B, {4: (2, 4, 5)}),
    'flower': (S.THINGS_A, {2: (12, 13), 5: (6, 7), 7: (15, 9)}), 'rabbit': (S.THINGS_A, {7: (15, 9, 9)}),
    'post': (S.THINGS_B, {7: (15, 9, 9), 6: (12, 13), 4: (2, 4)}),
}


def thing_paint(level, k):
    if k in (0, 1): return 'lamp' if level == 1 else 'flower' if level == 2 else 'post'
    if k in (2, 3, 4): return ('bubble', 'slime', 'wave', 'wave')[level - 1]
    if k == 5: return 'face' if level == 1 else 'rabbit'
    if k in (6, 7, 8): return 'splash'
    return 'hand' if k < 0x0D else 'green' if k == 0x0D else 'pink'


BODY_PAINT = {      # {body: (dark to light)} in the level's set
    1: {1: (1, 2, 4, 5, 6), 3: (8, 9, 10, 11, 12), 5: (8, 9, 11, 12), 7: (8, 9, 11, 12), 8: (8, 9, 11, 12)},
    2: {1: (1, 2, 4, 5, 6), 3: (8, 9, 10, 11), 5: (12, 13, 14, 15), 7: (12, 13, 14, 15), 8: (12, 13, 14, 15)},
    3: {1: (1, 2, 4, 5, 6), 3: (1, 2, 4, 5), 5: (8, 9, 10, 11, 12), 7: (8, 9, 10, 11, 12), 8: (8, 9, 10, 11, 12)},
    4: {1: (1, 2, 4, 5), 3: (6, 7, 8, 9), 5: (13, 14, 11, 12), 7: (13, 14, 11, 12), 8: (13, 14, 11, 12)},
}
ICON_PAINT = {
    0x03: (S.ITEMS_A, {7: (1, 2, 4, 5)}), 0x4E: (S.ITEMS_A, {5: (13, 14, 15)}), 0x31: (S.ITEMS_A, {3: (2, 4, 5)}),
    0x38: (S.ITEMS_B, {5: (10, 11, 12)}), 0x4C: (S.ITEMS_A, {6: (9, 10, 11, 12)}), 0x4B: (S.ITEMS_B, {4: (2, 4, 5)}),
    0x4D: (S.ITEMS_A, {6: (9, 10, 11, 12)}), 0x04: (S.ITEMS_A, {2: (6, 7, 8)}), 0x43: (S.ITEMS_B, {7: (4, 5, 6)}),
    0x05: (S.ITEMS_A, {7: (6, 7, 8, 5)}), 0x4F: (S.THINGS_A, {7: (2, 4, 5)}),
}


# --- files -------------------------------------------------------------------

def save(name, pixels, pal):
    im = Image.new('P', (len(pixels[0]), len(pixels)))
    im.putpalette([v for c in pal for v in c])
    im.putdata([v for row in pixels for v in row])
    path = os.path.join(ROOT, 'art', name + '.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im.save(path)


def white(m, a, wide, high):
    return [[7 if v else 0 for v in row] for row in bits(m, a, wide, high)]


def fonts(m):
    pal = P.world()
    for i, n in enumerate(('letters', 'digits', 'small')):
        a = FONT_AT + m.word(FONT_AT + 4 + 2*i)
        b = bits(m, a + 4, m[a], m[a + 1])
        shade = [7, 7, 6, 6, 6, 5, 5, 4, 4, 4, 2, 2, 1, 1] if m[a + 1] == 14 else [7, 7, 6, 6, 5, 4, 2, 2]
        save('font/' + n, [[FONT*8 + shade[y] if v else CLEAR for v in row] for y, row in enumerate(b)], pal)


def icons(m):
    e = entries(m, TILES, True)
    for t in tables.ICONS:
        s, ramps = ICON_PAINT[t]
        save('icons/t%02X' % t, paint_set(coloured(m, e[t]), s, ramps, solid=False), P.sprites())


def figures(m):
    import skater
    skater.paint(m, save)
    e = entries(m, FIGURES, False)
    logo = bits(m, e[0x21][1], 9, 40)
    out = []
    for y, row in enumerate(logo):
        line = []
        for x, v in enumerate(row):
            r = y % 20
            t = 7 if r < 3 else 6 if r < 7 else 5 if r < 11 else 4 if r < 15 else 2
            line.append(LOGO*8 + t if v else CLEAR)
        out.append(line)
    save('figures/logo', out, P.world())
    for i in (0x11, 0x12, 0x13, 0x14):
        b = white(m, *e[i][1:4])
        disc = bits(m, *e[0x15][1:4])
        air = [[not v for v in row] for row in disc]
        out = []
        for y, row in enumerate(b):
            line = []
            for x, v in enumerate(row):
                if v: line.append(P.COINS*16 + (7 if y < 5 else 6 if y < 10 else 5))
                elif air[y][x]: line.append(CLEAR)
                else: line.append(P.COINS*16 + (2 if y < 8 else 1))
            out.append(line)
        save('figures/' + tables.FIGURE_NAMES[i], out, P.sprites())
    for i in (0x19, 0x1B, 0x1D):
        save('figures/' + tables.FIGURE_NAMES[i], paint_set(white(m, *e[i][1:4]), P.SMOKE, {7: (2, 4, 5, 6, 7)}), P.sprites())


def level(n):
    m = Memory(n)
    for i, e in enumerate(entries(m, TILES, True)):
        if i and i != 0x50:
            save('level%d/t%02X' % (n, i), paint(coloured(m, e), tile_of(n, i)), P.world())
    for i, e in enumerate(entries(m, THINGS, True)):
        s, ramps = THING_PAINT[thing_paint(n, i)]
        # The black in a balloon is its shine, and in a bubble its light.
        shine = {0x0D: 5, 0x0E: 8}.get(i, 7 if n == 1 and i in (2, 3, 4) else 0)
        save('things%d/k%X' % (n, i), paint_set(coloured(m, e), s, ramps, dark=shine), P.sprites())
    all_ = entries(m, BODIES, False)
    for i in (1, 3, 5, 7, 8):
        mask = bits(m, all_[i + 1][1], 3, 24)
        p = white(m, all_[i][1], 3, 24)
        s = P.BODY + n - 1
        r = BODY_PAINT[n][i]
        out = [[(s*16 + r[min(len(r) - 1, (lit(p, None, x, y) - 2)*len(r)//6)] if p[y][x] else s*16) if p[y][x] or mask[y][x] else CLEAR
                for x in range(24)] for y in range(24)]
        save('bodies%d/b%d' % (n, i), out, P.sprites())


def main():
    m = Memory(1)
    want = sys.argv[1:] or ['font', 'icons', 'figures', 'level1', 'level2', 'level3', 'level4']
    for w in want:
        if w == 'font': fonts(m)
        elif w == 'icons': icons(m)
        elif w == 'figures': figures(m)
        elif w == 'screens':
            import screens
            screens.main(save)
        else: level(int(w[5:]))


if __name__ == '__main__':
    main()
