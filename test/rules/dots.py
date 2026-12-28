#!/usr/bin/env python3
"""As rules.py for one run, and compares the pixels and the cells that the
original's skater sees with those of the rules.  usage: dots.py LEVEL SEED PASS"""
import sys
from rules import *
from original import PASS
level, seed, last = (int(a) for a in sys.argv[1:4])
rng = random.Random(seed); o = Original(level); u = Ours(o.level_memory); stick = driver(rng); o.to_life(); n = 0; pos = os.environ.get('PLACE')
if pos: o.place(int(pos))
while n < last:
    take(o, u.me); C.c_uint16.in_dll(u.lib, 'skate_x').value = o.w(0xAA72); C.c_uint8.in_dll(u.lib, 'skate_y').value = o[0xAA71]; C.c_uint16.in_dll(u.lib, 'random_at').value = o.w(0x81A0) & 0x7FF; u.lib.rules_start(); o.to_pass()
    while n < last:
        s = next(stick); n += 1
        if n == last:
            o.keys(''.join(k for b, k in ((8, o.right), (16, o.left), (4, o.up), (2, o.down), (1, o.fire)) if s & b))
            for a in range(0xA4B0, 0xA4D8): o[a] = 0
            print('reaches the skater', o.run(0xA19A, 14))
            print([ (o.run(a,14), hex(a), [hex(x) for x in o.s.registers[:12]], o[0x842D], o[0x842F], o[0xAA71]) for a in (0xA252,0xBBDA,0xBC1E,0xA266,0xBBDA,0xBC1E)] if '-t' in sys.argv else ''); buf = o[0xF100:0xFF00]; cells = o[0xD400:0xD5C0]
        r = o.step(s) if n != last else o.run(PASS, 14)
        C.c_uint8.in_dll(u.lib, 'spin').value = o.turned
        u.lib.rules_pass(C.c_uint8(s))
        if u.pass_did & 0xC0: break
    else: break
    o.to_life()
    if pos: o.place(int(pos))
c = u.array('cells', 14*32 + 128)[64:-64]
print('cells', [(i // 32, i % 32, hex(a), hex(b)) for i, (a, b) in enumerate(zip(cells, c)) if a != b][:20])
bad = []
for y in range(112):
    for x in range(224):
        C.c_uint8.in_dll(u.lib, 'probe_x').value = x; C.c_uint8.in_dll(u.lib, 'probe_y').value = y
        C.c_uint8.in_dll(u.lib, 'hit_mask').value = m = 0x80 >> (x & 7)
        v = buf[(111 - y)*32 + (x >> 3)] & m
        if v != u.lib.dot() & 255: bad.append((x, y, v))
print('pixels', len(bad), [b for b in bad if abs(b[0] - (u.skate_x >> 8)) < 20][:20]); print(differences(state_original(o), state_ours(u), 0), [o[a] for a in range(0x8136, 0x813F)], u.skate_x >> 8, u.skate_y)
print('skater', o[0xAA73], o[0xAA71], u.skate_x >> 8, u.skate_y, 'things in view', [(i//32, i%32, hex(v), hex(o[0x7CFD + 8*(v - 0x50)]), hex(cells[(i + 5) % 448])) for i, v in enumerate(cells) if 0x50 <= v < 0x80])
