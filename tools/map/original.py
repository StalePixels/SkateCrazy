"""The memory of the original with the place in the tape file of every byte, and
its sets of pictures. The other tools here read the original through this."""
import os

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, '../..'))
TAPE = os.path.join(ROOT, 'original', 'SKATECRZ.TAP')

# name: (offset in the file, first address, length)
BLOCKS = {
    'screen':  (551, 0x4000, 6912),
    'font':    (7467, 0x6270, 752),
    'figures': (8223, 0xD600, 6144),
    'main':    (14371, 0x7300, 19200),
    'sound':   (33575, 0xF100, 999),
    'ending':  (68402, 0x4000, 6912),
}
LEVELS = [((34578, 0xBF00, 5376), (39958, 0x6600, 3072)),
          ((43034, 0xBF00, 5376), (48414, 0x6600, 3072)),
          ((51490, 0xBF00, 5376), (56870, 0x6600, 3072)),
          ((59946, 0xBF00, 5376), (65326, 0x6600, 3072))]
for i, (a, b) in enumerate(LEVELS):
    BLOCKS['set%d' % (i + 1)] = a
    BLOCKS['map%d' % (i + 1)] = b


def tape():
    with open(TAPE, 'rb') as f:
        return f.read()


class Memory:
    """The bytes of one level, by address. where(a) is the offset in the file."""
    def __init__(self, level=1):
        t = tape()
        self.data = bytearray(65536)
        self.place = {}
        for name in ('screen', 'font', 'figures', 'main', 'sound', 'set%d' % level, 'map%d' % level):
            at, first, n = BLOCKS[name]
            self.data[first:first + n] = t[at:at + n]
            self.place[name] = (first, n, at)

    def __getitem__(self, a):
        return self.data[a]

    def word(self, a):
        return self.data[a] | self.data[a + 1] << 8

    def where(self, a):
        for first, n, at in self.place.values():
            if first <= a < first + n and first != 0x4000:
                return at + a - first
        raise ValueError('0x%04X is not from the tape' % a)


def entries(m, base, four):
    """The pictures of a set: (header, pixels, bytes a row, rows, colours or 0).

    A set starts with the number of pictures. At base + 4 there is an offset from
    base for each one, and with `four` a second one, to its colours. A picture
    has 4 bytes before its pixels: bytes a row, rows, last pixel, shift."""
    out = []
    for i in range(m[base]):
        a = base + m.word(base + 4 + i*(4 if four else 2))
        c = base + m.word(base + 6 + i*4) if four else 0
        out.append((a, a + 4, m[a], m[a + 1], c))
    return out


FONT, FIGURES, BODIES, THINGS, TILES = 0x6270, 0xD600, 0xBF00, 0xC200, 0xC500
