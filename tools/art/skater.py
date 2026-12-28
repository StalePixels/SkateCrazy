"""The colours of the skater: grey hair, a red jacket with yellow sleeves, green
trousers and blue skates, as on the loading screen. A frame is a list of boxes
in the original's shape, each with a part of the body. A later box covers an
earlier one. Around the shape there is a dark line, so that it stands out from the
course."""
import palette as P
from original import FIGURES, entries
import tables

H, S, J, A, T, K = 'hair', 'skin', 'jacket', 'sleeve', 'trousers', 'skates'
TONES = {H: (1, 2, 14), S: (4, 5, 6), J: (7, 8, 8), A: (9, 10, 10), T: (11, 12, 12), K: (13, 15, 15)}

# x and y of the first corner, x and y of the last one, the part
FRAMES = {
    0x00: [(0, 0, 23, 6, H), (0, 7, 23, 13, S), (0, 7, 3, 11, H), (0, 13, 23, 22, J), (5, 15, 9, 19, A), (6, 20, 9, 21, S),
           (0, 23, 23, 27, T), (0, 28, 23, 31, K), (0, 24, 2, 31, K)],
    0x02: [(0, 0, 31, 6, H), (10, 7, 31, 13, S), (0, 8, 11, 11, H), (5, 13, 20, 21, J), (14, 15, 18, 21, A), (18, 18, 24, 22, S),
           (8, 22, 20, 28, T), (4, 24, 11, 31, K), (14, 28, 24, 31, K)],
    0x04: [(0, 0, 39, 6, H), (11, 7, 39, 13, S), (0, 8, 12, 11, H), (2, 13, 15, 19, J), (13, 15, 21, 19, A), (22, 15, 28, 19, S),
           (3, 20, 24, 27, T), (0, 20, 5, 26, K), (18, 28, 28, 31, K)],
    0x06: [(0, 0, 31, 6, H), (10, 7, 31, 13, S), (0, 8, 11, 11, H), (9, 13, 17, 22, J), (4, 13, 8, 21, A), (18, 17, 23, 22, S),
           (5, 22, 15, 28, T), (2, 26, 7, 31, K), (14, 24, 24, 29, K)],
    0x07: [(0, 0, 39, 6, H), (11, 7, 39, 12, S), (0, 8, 11, 11, H), (8, 12, 16, 18, J), (2, 12, 8, 17, A), (2, 17, 6, 20, S),
           (10, 16, 21, 22, T), (22, 17, 28, 21, S), (6, 22, 14, 26, T), (0, 24, 6, 29, K), (15, 23, 28, 30, K)],
    0x08: [(17, 0, 39, 6, H), (18, 7, 39, 11, S), (17, 7, 19, 10, H), (8, 8, 17, 15, J), (3, 14, 12, 19, T), (0, 17, 6, 24, K),
           (0, 12, 5, 16, K), (17, 12, 24, 19, A), (24, 13, 31, 18, S), (21, 19, 27, 23, S)],
    0x09: [(10, 12, 17, 19, J), (0, 1, 13, 5, K), (3, 6, 12, 15, T), (17, 2, 29, 10, H), (19, 11, 29, 15, S), (16, 16, 25, 23, A),
           (26, 16, 31, 23, S)],
    0x0A: [(8, 8, 15, 18, J), (0, 16, 7, 23, K), (2, 6, 8, 16, T), (10, 1, 21, 7, H), (15, 8, 24, 13, S), (8, 16, 15, 19, A)],
    0x0B: [(0, 0, 31, 6, H), (0, 7, 31, 11, S), (0, 8, 3, 11, H), (0, 12, 13, 19, J), (0, 14, 4, 19, A), (14, 12, 19, 16, S),
           (3, 20, 14, 23, T), (3, 24, 16, 31, K)],
    0x0C: [(8, 0, 39, 5, H), (5, 5, 10, 12, H), (9, 7, 16, 15, S), (5, 16, 16, 23, J), (15, 12, 22, 19, A), (20, 8, 26, 14, S),
           (14, 19, 22, 26, T), (22, 20, 28, 28, K), (4, 20, 8, 25, A), (4, 26, 10, 31, S), (15, 26, 24, 31, K)],
    0x0D: [(0, 0, 39, 8, H), (0, 12, 13, 18, H), (3, 16, 15, 23, S), (0, 24, 16, 31, J), (16, 16, 27, 31, T), (21, 11, 27, 17, K),
           (26, 18, 31, 26, K)],
    0x0E: [(10, 12, 16, 20, J), (0, 0, 8, 6, K), (5, 4, 13, 14, T), (17, 3, 23, 20, H), (13, 9, 18, 14, S), (12, 17, 17, 23, A)],
    0x0F: [(5, 8, 13, 15, J), (9, 0, 20, 5, H), (9, 6, 18, 10, S), (18, 4, 25, 11, A), (11, 12, 23, 15, T), (23, 11, 29, 15, K),
           (5, 1, 8, 6, A), (0, 11, 5, 15, K)],
    0x10: [(0, 0, 39, 6, H), (10, 7, 20, 11, S), (21, 7, 26, 9, S), (17, 10, 26, 14, A), (7, 12, 17, 20, J), (17, 18, 23, 22, S),
           (8, 21, 19, 27, T), (4, 24, 11, 29, K), (14, 28, 23, 31, K)],
    0x1F: [(12, 13, 20, 18, J), (16, 1, 24, 7, K), (9, 6, 18, 13, T), (2, 10, 12, 23, H), (6, 13, 12, 17, S)],
    0x20: [(4, 14, 14, 21, J), (0, 0, 10, 8, H), (0, 8, 5, 12, H), (6, 9, 12, 13, S), (11, 9, 18, 17, T), (15, 16, 22, 23, K)],
}


def tone(b, x, y):
    h, w = len(b), len(b[0])
    on = lambda i, j: 0 <= i < w and 0 <= j < h and b[j][i]
    if not on(x, y - 1): return 2
    return 0 if not on(x, y + 1) else 1


def paint(m, save):
    figures = entries(m, FIGURES, False)
    for n, boxes in FRAMES.items():
        head, a, wide, high, c = figures[n]
        b = [[m[a + y*wide + (x >> 3)] >> (7 - (x & 7)) & 1 for x in range(wide*8)] for y in range(high)]
        out = [[P.CLEAR]*(wide*8) for _ in range(high)]
        for y in range(high):
            for x in range(wide*8):
                if b[y][x]:
                    part = J
                    for x0, y0, x1, y1, p in boxes:
                        if x0 <= x <= x1 and y0 <= y <= y1: part = p
                    out[y][x] = P.SKATER*16 + TONES[part][tone(b, x, y)]
                elif any(0 <= x + i < wide*8 and 0 <= y + j < high and b[y + j][x + i] for i, j in ((1, 0), (-1, 0), (0, 1), (0, -1))):
                    out[y][x] = P.SKATER*16
        save('figures/' + tables.FIGURE_NAMES[n], out, P.sprites())
