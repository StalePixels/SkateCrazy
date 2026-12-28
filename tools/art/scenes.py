#!/usr/bin/env python3
"""The backdrops: four pictures of 320 x 112 pixels, drawn here from nothing. They
go round, so the left edge joins the right one. They have quiet colours, so that
the course stands out from them.

usage: tools/art/scenes.py [PNG]   writes data/scenes.bin, and a sheet to look at

The file is for the tilemap (src/view/panel.c): 4 addresses, then for each scene
the number of tiles, 0, 8 palettes of 16 colours in 2 bytes, 40 x 14 cells of a
tile and an attribute, and the tiles, 32 bytes each."""
import os
import random
import struct
import sys

TOP = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '../..'))
W, H = 320, 112
FIRST_TILE, MOST_TILES, FIRST_PALETTE = 104, 152, 8


class Picture:
    def __init__(self):
        self.p = [[(0, 0, 0)]*W for _ in range(H)]
    def dot(self, x, y, c):
        if 0 <= y < H: self.p[y][x % W] = c
    def box(self, x, y, w, h, c):
        for j in range(y, y + h):
            for i in range(x, x + w): self.dot(i, j, c)
    def bands(self, bands):
        """[(first row, colour)]: a sky in flat steps"""
        for y in range(H):
            c = [c for a, c in bands if y >= a][-1]
            for x in range(W): self.p[y][x] = c


def city():
    q = Picture()
    q.bands([(0, (1, 2, 5)), (16, (2, 3, 5)), (32, (3, 4, 6)), (48, (4, 5, 6)), (64, (5, 5, 6)), (80, (6, 5, 5)), (96, (6, 6, 5))])
    r = random.Random(5)
    # the far row, flat
    x = 0
    while x < W:
        w = r.choice((16, 24, 32)); h = r.choice((40, 48, 56, 64))
        q.box(x, H - h, w, h, (3, 4, 5))
        if r.random() < .4: q.box(x + 8, H - h - 8, 8, 8, (3, 4, 5))
        x += w
    # the near row, with windows
    x = 0; far = (2, 2, 4); side = (1, 2, 3)
    while x < W:
        w = r.choice((24, 32, 40)); w = min(w, W - x); h = r.choice((24, 32, 32, 40, 48))
        q.box(x, H - h, w, h, far); q.box(x + w - 8, H - h, 8, h, side)
        kind = r.randrange(3)
        for j in range(H - h, H, 8):
            for i in range(x, x + w - 8, 8):
                lit = (5, 4, 3) if kind == r.randrange(4) else (3, 3, 5)
                if kind == 0: q.box(i + 2, j + 2, 4, 4, lit)
                elif kind == 1: q.box(i + 1, j + 3, 2, 3, lit); q.box(i + 5, j + 3, 2, 3, (3, 3, 5))
                else: q.box(i, j + 2, 8, 2, (3, 3, 5))
        x += w
    # two cranes
    for cx, top in ((72, 16), (232, 24)):
        c = (3, 3, 4)
        for y in range(top, H - 24):
            q.dot(cx, y, c); q.dot(cx + 5, y, c)
            q.dot(cx + (y % 8 if y % 8 < 6 else 5), y, c)
        q.box(cx - 24, top, 72, 1, c); q.box(cx - 24, top + 4, 72, 1, c)
        for i in range(cx - 24, cx + 48, 4): q.dot(i, top + 1, c); q.dot(i + 1, top + 2, c); q.dot(i + 2, top + 3, c)
        q.box(cx - 24, top + 5, 8, 6, c); q.box(cx + 40, top + 5, 1, 24, c)
    return q


def tunnel():
    q = Picture()
    wall, line, light, dark = (1, 1, 2), (0, 1, 1), (1, 2, 3), (0, 0, 1)
    q.box(0, 0, W, H, wall)
    # glazed tiles
    for y in range(0, H, 8):
        q.box(0, y + 7, W, 1, line)
        for x in range(0, W, 16):
            q.box(x + (8 if y & 8 else 0), y, 1, 7, line)
            q.box(x + (8 if y & 8 else 0) + 1, y, 15, 1, light if y < 72 else wall)
    # a band of colour, and the pipes under the roof
    q.box(0, 48, W, 8, (3, 1, 1)); q.box(0, 48, W, 1, (4, 2, 2)); q.box(0, 55, W, 1, (2, 0, 0))
    for y, c in ((10, (2, 2, 3)), (18, (3, 2, 1))):
        q.box(0, y, W, 4, c); q.box(0, y, W, 1, tuple(v + 1 for v in c)); q.box(0, y + 4, W, 1, dark)
        for x in range(12, W, 40): q.box(x, y - 1, 4, 6, tuple(v + 1 for v in c))
    # ribs of the tunnel
    for x in range(32, W, 80):
        q.box(x, 0, 16, H, (1, 2, 2)); q.box(x, 0, 2, H, (2, 3, 4)); q.box(x + 14, 0, 2, H, dark)
        for y in range(4, H, 16): q.box(x + 6, y, 3, 3, (2, 3, 4)); q.dot(x + 8, y + 2, dark)
    # lamps, each with its light on the wall
    for x in range(72, W, 160):
        for j in range(26, 48):
            for i in range(-(j - 20), j - 20):
                if q.p[j][(x + i) % W] == wall: q.dot(x + i, j, (2, 2, 2))
        q.box(x - 8, 24, 16, 3, (7, 7, 4)); q.box(x - 8, 22, 16, 2, (3, 3, 3))
    # posters
    for n, x in enumerate((144, 224, 304)):
        a, b = (((2, 3, 4), (4, 4, 3)), ((3, 2, 3), (4, 3, 2)), ((2, 3, 2), (4, 4, 2)))[n]
        q.box(x - 8, 64, 24, 32, (3, 3, 3)); q.box(x - 6, 66, 20, 28, a)
        q.box(x - 3, 70, 14, 8, b); q.box(x - 3, 82, 14, 2, b); q.box(x - 3, 86, 9, 2, b)
    return q


def street():
    q = Picture()
    q.bands([(0, (1, 1, 4)), (8, (2, 1, 4)), (16, (3, 2, 5)), (24, (4, 3, 5)), (32, (5, 4, 5))])
    fronts = [((3, 2, 3), (2, 1, 2)), ((2, 2, 4), (1, 1, 3)), ((3, 3, 3), (2, 2, 2)), ((2, 3, 4), (1, 2, 3))]
    x = 0
    for n, w in enumerate((64, 80, 56, 64, 56)):
        wall, dark = fronts[n % 4]
        top = (24, 16, 32, 24, 32)[n]
        q.box(x, top, w, H - top, wall)
        q.box(x, top, w, 2, tuple(min(7, v + 1) for v in wall)); q.box(x, top + 2, w, 1, dark)
        q.box(x + w - 1, top, 1, H - top, dark)
        # windows of two floors
        for y in range(top + 8, 58, 24):
            for i in range(x + 8, x + w - 15, 16):
                lit = (i*3 + y*5 + n*7) % 5 == 0
                q.box(i, y, 8, 12, dark); q.box(i + 1, y + 1, 6, 10, (5, 4, 3) if lit else (2, 3, 5))
                q.box(i, y + 5, 8, 1, dark); q.box(i, y + 12, 8, 1, tuple(min(7, v + 1) for v in wall))
        # the shop: a sign, a blind with stripes, the window
        q.box(x + 4, 72, w - 8, 6, dark); q.box(x + 12, 74, w - 32, 2, (5, 5, 4))
        c = ((4, 1, 1), (1, 3, 2), (1, 2, 4), (4, 3, 1), (3, 1, 3))[n]
        for i in range(x + 4, x + w - 4):
            for y in range(78, 88):
                q.dot(i, y, c if (i - x)//4 & 1 else (5, 5, 5))
            if (i - x) % 4 in (1, 2): q.dot(i, 88, c if (i - x)//4 & 1 else (5, 5, 5))
        q.box(x + 8, 90, w - 16, H - 90, (4, 4, 3)); q.box(x + 8, 90, w - 16, 1, dark)
        for i in range(x + 8, x + w - 8, 16): q.box(i, 90, 1, H - 90, dark)
        x += w
    return q


def park():
    q = Picture()
    q.bands([(0, (2, 4, 6)), (16, (3, 5, 6)), (32, (3, 5, 7)), (48, (4, 6, 7)), (64, (5, 6, 7))])
    cloud = [(6, 7, 7), (5, 6, 7)]
    for x, y, n in ((24, 14, 3), (120, 26, 4), (208, 10, 3)):
        for i in range(n):
            for j in range(-6 + (i & 1)*2, 3):
                k = int((36 - (j*6//7)**2)**.5) if abs(j) < 7 else 0
                q.box(x + i*8 - k, y + j, 2*k, 1, cloud[0] if j < 0 else cloud[1])
    # hills
    import math
    for base, high, step, c, edge in ((74, 10, 1, (3, 5, 5), (4, 6, 5)), (86, 7, 2, (2, 4, 3), (3, 5, 3))):
        for x in range(W):
            t = int(base - high*math.sin(2*math.pi*x*step/W + base) - high/2*math.sin(2*math.pi*x*(step + 2)/W))
            q.box(x, t, 1, H - t, c); q.box(x, t, 1, 2, edge)
    # trees
    for x, y, r in ((40, 74, 14), (68, 80, 10), (150, 72, 15), (250, 76, 13), (300, 80, 11)):
        q.box(x - 1, y, 3, 28, (2, 2, 2))
        for j in range(-r, r + 1):
            k = int((r*r - j*j)**.5)
            for i in range(-k, k + 1):
                c = (2, 4, 2) if i + j < -r//3 else (1, 3, 2) if i + j < r//2 else (1, 2, 2)
                q.dot(x + i, y + j, c)
    # the grass
    q.box(0, 104, W, 8, (2, 4, 2)); q.box(0, 104, W, 1, (3, 5, 2))
    return q


def pack(q, name):
    tiles, cells, sets = {}, [], []
    all_ = []
    for y in range(0, H, 8):
        for x in range(0, W, 8):
            all_.append(tuple(q.p[y + j][x + i] for j in range(8) for i in range(8)))
    # the palettes: the tiles with the most colours first
    for t in sorted(set(all_), key=lambda t: (-len(set(t)), t)):
        need = set(t)
        fit = [s for s in sets if len(s | need) <= 15]
        if fit: max(fit, key=lambda s: len(s & need)).update(need)
        else: sets.append(set(need))
    if len(sets) > 8: sys.exit('%s: %d palettes' % (name, len(sets)))
    orders = []
    for s in sets:
        o = sorted(s); o[3:3] = [None]      # colour 3 is no colour
        orders.append((o + [None]*16)[:16] if len(o) > 3 else (o + [None]*16)[:16])
    out = bytearray()
    for t in all_:
        n = next(i for i, s in enumerate(sets) if set(t) <= s)
        if len(sets[n]) <= 3: order = orders[n]
        else: order = orders[n]
        v = [order.index(c) for c in t]
        data = bytes(v[i] << 4 | v[i + 1] for i in range(0, 64, 2))
        if data not in tiles:
            tiles[data] = len(tiles)
        cells.append((FIRST_TILE + tiles[data], (FIRST_PALETTE + n) << 4))
    if len(tiles) > MOST_TILES: sys.exit('%s: %d tiles, the most is %d' % (name, len(tiles), MOST_TILES))
    out += bytes((len(tiles), 0))
    for n in range(8):
        for c in (orders[n] if n < len(orders) else [None]*16):
            r, g, b = c or (0, 0, 0)
            out += bytes((r << 5 | g << 2 | b >> 1, b & 1))
    for c in cells: out += bytes(c)
    for t in tiles: out += t
    print('%s: %d tiles, %d palettes' % (name, len(tiles), len(sets)))
    return bytes(out)


def main():
    pictures = [(f.__name__, f()) for f in (city, tunnel, street, park)]
    if len(sys.argv) > 1:
        from PIL import Image
        im = Image.new('RGB', (W, (H + 4)*4))
        for n, (_, q) in enumerate(pictures):
            for y in range(H):
                for x in range(W): im.putpixel((x, n*(H + 4) + y), tuple(v*255//7 for v in q.p[y][x]))
        im.resize((W*3, im.height*3), 0).save(sys.argv[1])
    out, heads = b'', []
    for name, q in pictures:
        heads.append(8 + len(out)); out += pack(q, name)
    os.makedirs(os.path.join(TOP, 'data'), exist_ok=True)
    with open(os.path.join(TOP, 'data/scenes.bin'), 'wb') as f: f.write(struct.pack('<4H', *heads) + out)
    print(len(out) + 8, 'bytes')


if __name__ == '__main__':
    main()
