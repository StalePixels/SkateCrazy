"""The original on a simulated 128K Spectrum. ORIGINAL names the tape file."""
import os
from skoolkit import CSimulator
from skoolkit.simutils import from_memory
from skoolkit.pagingtracer import Memory

FRAME = 70908
ROWS = ['cZXCV', 'ASDFG', 'QWERT', '12345', '09876', 'POIUY', 'eLKJH', 'sSMNB']
PASS, LIFE, MAIN, SCROLL = 0x8BD5, 0x90CA, 0x823F, 0x8273
RUNS, DEAD = 0, 1
# (block, first address) of the program, and of each level
PROGRAM = [(551, 0x4000, 6912), (7467, 0x6270, 752), (8223, 0xD600, 6144), (14371, 0x7300, 19200), (33575, 0xF100, 999)]
LEVELS = [(34578, 39958), (43034, 48414), (51490, 56870), (59946, 65326)]

def tape():
    name = os.environ.get('ORIGINAL')
    if not name: raise SystemExit('ORIGINAL: the path of the tape file')
    return open(name, 'rb').read()

class Original:
    def __init__(self, level=0, keys='LHQAM'):
        t = tape(); m = bytearray(65536)
        for at, to, n in PROGRAM + [(LEVELS[level][0], 0xBF00, 5376), (LEVELS[level][1], 0x6600, 3072)]:
            m[to:to + n] = t[at:at + n]
        self.level_memory = bytes(m)
        # The smoke of a can stays out of the picture. The original draws it with
        # the mask of something else, and its pixels then count as ground.
        m[0x9693:0x9696] = bytes(3)
        banks = [bytearray(16384) for _ in range(8)]
        banks[5][:] = m[0x4000:0x8000]; banks[2][:] = m[0x8000:0xC000]; banks[0][:] = m[0xC000:]
        self.M = M = Memory(banks, 0x10, '128K'); M.convert()
        self.kb = [0]*8; self.o7 = 0x10; self.fffd = 0; self.log = []; self.border = 0
        self.s = from_memory(CSimulator, M, {'PC': 0x7300, 'SP': 0xBF00}, {'iff': 0, 'im': 1})
        self.s.set_tracer(self); self.pc = 0x7300
        self.right, self.left, self.up, self.down, self.fire = keys
        self.level = level; self.turned = 0
    def read_port(self, r, port):
        if port & 1 == 0:
            h = (port >> 8) ^ 255; v = 0
            for i in range(8):
                if h >> i & 1: v |= self.kb[i]
            return (v | 0x40) ^ 0xFF
        return 0xFF
    def write_port(self, r, port, v, off):
        if port & 0x8002 == 0 and not self.o7 & 32: self.M.out7ffd(v); self.o7 = v
        if port & 0xC002 == 0xC000: self.fffd = v
        elif port & 0xC002 == 0x8000: self.log.append((self.t, self.fffd, v))
    def keys(self, k=''):
        self.kb = [0]*8
        for c in k:
            for i, row in enumerate(ROWS):
                if c in row: self.kb[i] |= 1 << row.index(c)
    @property
    def t(self): return self.s.registers[25]
    def run(self, stop=0x10000, frames=0):
        self.s.trace(self.pc, stop, 0, self.t + int(frames*FRAME), 1, None, None, None, None, None)
        self.pc = self.s.registers[24]
        return self.pc == stop
    def __getitem__(self, a):
        if isinstance(a, slice): return bytes(self.M.memory[x >> 14][x & 16383] for x in range(a.start, a.stop))
        return self.M.memory[a >> 14][a & 16383]
    def w(self, a): return self[a] | self[a + 1] << 8
    def __setitem__(self, a, v): self.M.memory[a >> 14][a & 16383] = v
    def tap(self, k, a=8, b=30):
        self.keys(k); self.run(0x10000, a); self.keys(); self.run(0x10000, b)
    def hold(self, on):
        """the start of a life waits, so that a pass that ends in one stops there"""
        self[LIFE], self[LIFE + 1] = (0x18, 0xFE) if on else (0xF3, 0xCD)
    def to_life(self):
        """to the start of the next life, through the title and the menus"""
        self.hold(True)
        if self.t < FRAME*50:
            self.run(0x10000, 100); self.tap('M'); self.run(0x10000, 300); self.tap('M', 6, 60)
            self.tap('4', 8, 60); self.tap('C', 8, 60); self.tap('C', 8, 60)
        for i in range(60):
            self.keys('M' if i % 2 and i > 8 or self[0x7E79] != 3 else '')
            if self.pc == LIFE or self.run(LIFE, 30): self.keys(); self.hold(False); return True
        self.keys(); return False
    def to_pass(self): r = self.run(PASS, 400); self.hold(True); return r
    def step(self, stick):
        """one pass with this stick. DEAD: it does not come back to the loop"""
        self.keys(''.join(k for b, k in ((8, self.right), (16, self.left), (4, self.up), (2, self.down), (1, self.fire)) if stick & b))
        for a in range(0xA4B0, 0xA4D8): self[a] = 0
        self.run(MAIN, 3)
        # The interrupt that shows the last picture looks for turns of the stick.
        # After it, the pass scrolls, and later it reads what the interrupt found.
        if not self.run(SCROLL, 9): return DEAD
        self.turned = self[0x8C70]
        return RUNS if self.run(PASS, 14) else DEAD
    def place(self, half, rng=None):
        """moves the start of this life along the map"""
        a = 0x6704; h = 0
        while (a - 0x6704)*2 < half:
            a += h + 1
            if self[a] == 0xFE: return
            if self[a] == 0xFF: h = self[a + 1] & 15; a += 4
        p = (a - 0x6704)*2
        self[0x80B7] = p & 255; self[0x80B8] = p >> 8; self[0x80BF] = h
        for b in (0x7F2B, 0x7F50): self[b] = p & 255; self[b + 1] = p >> 8; self[b + 8] = h
