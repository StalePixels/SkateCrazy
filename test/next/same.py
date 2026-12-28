#!/usr/bin/env python3
"""The rules in the program on the Next beside the same rules on this computer,
which test/rules compares with the original.  usage: same.py [LEVEL:SEED ...]"""
import ctypes as C, os, random, struct, sys
from concurrent.futures import ThreadPoolExecutor
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE); sys.path.insert(0, os.path.join(HERE, '../rules'))
import next as nx
from rules import Ours, driver
from original import Original

VARS = [('skate_x', 2), ('skate_y', 1), ('speed', 1), ('going_left', 1), ('facing_left', 1), ('air', 1), ('air_kind', 1),
        ('hop', 1), ('ducking', 1), ('appearing', 1), ('going_back', 1), ('grounded', 1), ('scrolling', 1), ('random_at', 2),
        ('me', 40), ('bodies', 120), ('coins', 40), ('things', 376)]
SIZE = sum(n for _, n in VARS)

def split(b):
    d, at = {}, 0
    for v, n in VARS: d[v] = b[at:at + n]; at += n
    return d

def main(arg):
    level, seed = (int(x) for x in arg.split(':'))
    s = driver(random.Random(seed)); sticks = bytes(next(s) for _ in range(900))
    folder = os.path.join(nx.OUT, 'same%d_%d' % (level, seed)); os.makedirs(folder, exist_ok=True)
    path = os.path.join(folder, 'sticks'); open(path, 'wb').write(sticks)
    said, out = nx.run('same', name=os.path.basename(folder), seconds=300, env=dict(SKATE_STICKS=path, SKATE_LEVEL=str(level)))
    try: log = open(os.path.join(out, 'log'), 'rb').read()
    except OSError: return '%s: no log: %s' % (arg, said)
    rom = open(os.path.join(out, 'rom'), 'rb').read()
    u = Ours(Original(level).level_memory)
    (C.c_uint8*16384).in_dll(u.lib, 'rom')[:] = rom
    a = split(log[:SIZE])
    for v, n in VARS: C.memmove(C.addressof((C.c_uint8*n).in_dll(u.lib, v)), a[v], n)
    count = len(log)//SIZE
    for i in range(1, count):
        u.lib.rules_pass(C.c_uint8(sticks[i - 2] if i > 1 else 0))     # the first pass has none
        b = split(log[i*SIZE:(i + 1)*SIZE])
        for v, n in VARS:
            mine = bytes((C.c_uint8*n).in_dll(u.lib, v))
            if v == 'things': mine, b[v] = mine[:46*8], b[v][:46*8]
            if mine != b[v]:
                return '%s: DIFFERENT after pass %d: %s is %s, here %s; sticks %s' % (
                    arg, i, v, b[v][:42].hex(' '), mine[:42].hex(' '), list(sticks[max(0, i - 6):i]))
    return '%s: %d passes are the same; %s' % (arg, count - 1, said[-2:])

if __name__ == '__main__':
    with ThreadPoolExecutor(3) as pool: results = list(pool.map(main, sys.argv[1:] or ['0:1', '1:2', '2:3', '3:4']))
    print('\n'.join(results))
    sys.exit(any('are the same' not in r for r in results))
