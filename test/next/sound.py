#!/usr/bin/env python3
"""The AY values of each sound on the Next beside those of the original's own
player on a simulated 128K."""
import os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE); sys.path.insert(0, os.path.join(HERE, '../rules'))
import next as nx
from original import Original

PLAY, TICK, BACK = 0x5B03, 0x5B00, 0x5AF0

def call(o, at, a=0):
    r = o.s.registers
    sp = 0x5AE0
    o[sp], o[sp + 1] = BACK & 255, BACK >> 8
    r[0] = a; r[12] = sp; r[26] = 0
    o.pc = at; o.run(BACK, 2)

def ticks(pairs):
    """[(register, value)] to the registers after each tick: the mixer is the last write"""
    out, now = [], {}
    for reg, v in pairs:
        now[reg] = v
        if reg == 7: out.append(dict(now))
    return out

def sounding(t):
    """what can be heard: the volumes, and the tone and the noise of a channel with a volume"""
    out = []
    for c in (1, 2):
        v = t.get(8 + c, 0)
        out.append((v, t.get(2*c), t.get(2*c + 1), t[7] >> (3 + c) & 1, t.get(6) if not t[7] >> (3 + c) & 1 else None) if v else 0)
    return out

def main():
    said, out = nx.run('sound', seconds=200)
    good = 'END' in said[-1]
    for c in ((1,), (2,), (3,), (4,), (5,), (6,), (7,), (2, 6), (5, 3, 7), (4, 4)):
        o = Original(0); o.to_life(); o.to_pass(); o.log = []
        for _ in range(80): call(o, TICK)
        o.log = []
        for n in c:
            call(o, PLAY, n)
            for _ in range(4): call(o, TICK)
        for _ in range(70): call(o, TICK)
        a = [sounding(t) for t in ticks([(r, v) for _, r, v in o.log])]
        b = [sounding(t) for t in ticks([tuple(map(int, l.split('='))) for l in open(os.path.join(out, 'ay_' + '_'.join(map(str, c)))).read().split()])]
        trim = lambda s: s[next((i for i, x in enumerate(s) if x != [0, 0]), 0):]
        a, b = trim(a), trim(b)
        while a and a[-1] == [0, 0]: a.pop()
        while b and b[-1] == [0, 0]: b.pop()
        if '-v' in sys.argv and a != b: print('\n'.join('%s %s' % x for x in list(zip(a, b))[:12]))
        ok = a == b; good &= ok
        print('sounds', c, 'ticks', len(a), 'the same' if ok else 'DIFFERENT: %s' % [(i, x, y) for i, (x, y) in enumerate(zip(a, b)) if x != y][:3] + ' %d' % len(b))
    sys.exit(not good)

if __name__ == '__main__': main()
