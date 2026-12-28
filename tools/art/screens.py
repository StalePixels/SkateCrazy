"""The loading screen and the ending. Each pixel keeps the shape of the original.
Its colour comes from the Spectrum's colour and, for white and grey, from a box:
skin, hair, cloth. Dots on black become a smooth step. The light is from the top
left, so the lower right side of each part is in the shade."""
import palette as P
from original import BLOCKS, tape

WHITE, FACE, HAIR, AUBURN, EYES = P.GREY, P.SKIN, P.STEEL, P.BRICK, 'eyes'
RAMP_OF = {1: P.BLUE, 2: P.RED, 3: P.PINK, 4: P.GREEN, 5: P.WATER, 6: P.GOLD}
NIGHT = 16                      # a ramp of the background, after the 16 of the world

# x and y of the first corner, x and y of the last one, what white and grey are
LOADING = [(135, 22, 217, 75, HAIR), (165, 48, 206, 110, FACE), (204, 72, 220, 92, FACE), (182, 94, 204, 115, FACE),
           (107, 85, 137, 129, FACE), (176, 134, 208, 170, FACE), (172, 61, 180, 76, EYES), (184, 58, 195, 77, EYES),
           (208, 40, 217, 71, HAIR), (112, 86, 119, 93, EYES)]
ENDING = [(86, 22, 160, 90, AUBURN), (150, 22, 217, 71, HAIR), (121, 48, 163, 110, FACE), (165, 48, 206, 110, FACE),
          (204, 72, 220, 92, FACE), (182, 94, 204, 115, FACE), (128, 100, 170, 130, FACE), (99, 112, 122, 172, FACE),
          (176, 134, 208, 170, FACE), (133, 60, 146, 75, EYES), (150, 63, 157, 74, EYES), (172, 61, 180, 76, EYES),
          (184, 58, 195, 77, EYES), (104, 48, 121, 90, AUBURN), (150, 104, 168, 112, WHITE)]


def palette():
    p = P.world()
    for i, c in enumerate([(0, 0, 0), (0, 0, 1), (0, 0, 2), (0, 0, 3), (0, 1, 4), (0, 1, 5), (1, 2, 6), (1, 3, 7)]):
        p[NIGHT*8 + i] = P.rgb(c)
    return p


def pixels(name):
    at = BLOCKS[name][0]
    s = tape()[at:at + 6912]
    out = []
    for y in range(192):
        row = []
        for x in range(256):
            a = s[6144 + (y >> 3)*32 + (x >> 3)]
            v = s[((y & 0xC0) << 5) | ((y & 7) << 8) | ((y & 0x38) << 2) | (x >> 3)] >> (7 - (x & 7)) & 1
            row.append((a & 7 if v else a >> 3 & 7, a >> 6 & 1))
        out.append(row)
    return out


def eyes(p, boxes):
    """The white inside the line of each eye: from the middle of its box outwards."""
    found = set()
    for x0, y0, x1, y1, v in boxes:
        if v != EYES: continue
        todo = [(x, y) for x in range((x0*2 + x1)//3, (x0 + x1*2)//3 + 1) for y in range(y0 + 4, y0 + 8) if p[y][x][0] == 7]
        while todo:
            x, y = todo.pop()
            if x0 <= x <= x1 and y0 <= y <= y1 and p[y][x][0] == 7 and (x, y) not in found:
                found.add((x, y))
                todo += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
    return found


def paint(name, boxes, plain):
    """plain: boxes where dots stay dots"""
    p = pixels(name)
    white = eyes(p, boxes)

    def kind(x, y):
        r = WHITE
        for x0, y0, x1, y1, v in boxes:
            if v != EYES and x0 <= x <= x1 and y0 <= y <= y1: r = v
        return r

    at = lambda x, y: p[min(191, max(0, y))][min(255, max(0, x))][0]

    def dots(x, y):
        """black and colour in turn: at least 3 of the 4 next to it are different"""
        c = at(x, y)
        return sum((at(x + i, y + j) == 0) != (c == 0) for i, j in ((1, 0), (-1, 0), (0, 1), (0, -1))) >= 3

    d = [[dots(x, y) for x in range(256)] for y in range(192)]
    out = []
    for y in range(192):
        row = []
        for x in range(256):
            c, bright = p[y][x]
            # In a place of dots, how much of it is colour.
            near = [(i, j) for j in range(-3, 4) for i in range(-3, 4)
                    if 0 <= x + i < 256 and 0 <= y + j < 192]
            some = sum(d[y + j][x + i] for i, j in near)
            sky = not (x < 85 and y > 90)
            if any(x0 <= x <= x1 and y0 <= y <= y1 for x0, y0, x1, y1 in plain): some = 0
            if some >= 12 or (c == 0 and d[y][x] and some >= 6) or (sky and some >= 5 and c in (0, 1) and at(x, y) != 7 and
                    all(at(x + i, y + j) in (0, 1) for i, j in near)):
                colours = [at(x + i, y + j) for i, j in near]
                ink = [v for v in colours if v]
                if ink:
                    k = max(set(ink), key=ink.count)
                    part = len(ink)/len(colours)
                    if k == 1:
                        row.append(NIGHT*8 + max(0, min(7, int(part*6 + .3))))
                    elif k == 7:
                        row.append(kind(x, y)*8 + max(1, int(part*6)))
                    else:
                        row.append(RAMP_OF[k]*8 + max(1, min(4, int(part*5))))
                    continue
            if c == 0:
                row.append(0)
                continue
            if c == 7:
                r = EYES if (x, y) in white else kind(x, y)
                if r in (HAIR, AUBURN) and bright and y > 40: r = FACE
            else:
                r = RAMP_OF[c]
            # how far to another part, up and left, down and right
            up = next((n for n in range(1, 5) if at(x - n, y - n) != c), 5)
            down = next((n for n in range(1, 6) if at(x + n, y + n) != c), 6)
            t = 5
            if up == 1: t = 6
            if down <= 2: t = 3
            elif down <= 4: t = 4
            if not bright and r != HAIR: t -= 1
            if r == EYES:
                row.append(P.GREY*8 + (7 if down > 1 else 5))
                continue
            if r == WHITE: t += 1
            if r in (HAIR, AUBURN):
                t = max(3, min(7, 4 + (x + y*2) % 7//3 + (up == 1) - (down <= 2)))
            if c == 1 and x < 200 and y < 60:
                row.append(NIGHT*8 + 7 - min(3, y//18))
                continue
            row.append(r*8 + max(1, min(7, t)))
        out.append(row)
    return out


def main(save):
    save('loading/screen', paint('screen', LOADING, []), palette())
    save('ending/screen', paint('ending', ENDING, [(0, 0, 84, 80)]), palette())
