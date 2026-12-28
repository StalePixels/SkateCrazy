#!/usr/bin/env python3
"""Plays the original and the rules with the same stick, and compares the state
after each pass. See README.md.

usage: rules.py [LEVEL [SEED [PASSES]]]"""
import ctypes as C, os, random, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from original import Original, DEAD
from skoolkit import read_bin_file

u8, u16 = C.c_uint8, C.c_uint16
class Player(C.Structure):
    _fields_ = [('place', u16), ('half', u16), ('score', u8*7), ('lives', u8), ('minutes', u8), ('tens', u8), ('seconds', u8),
                ('tenths', u8), ('height', u8), ('spawn_state', u8), ('spawn_wait', u8), ('spawn', u8),
                ('spawn_rec', u8*4), ('item', u8*7), ('got', u8*7), ('cans', u8), ('scrolled', u8)]

class Ours:
    def __init__(self, level):
        self.lib = L = C.CDLL(os.environ.get('RULES_LIB', os.path.join(HERE, '../../build/map/rules.dylib')))
        (u8*65536).in_dll(L, 'original')[:] = level
        (u8*16384).in_dll(L, 'rom')[:] = read_bin_file(os.path.join(os.path.dirname(__import__('skoolkit').__file__), 'resources/128-1.rom'))
        self.me = Player.in_dll(L, 'me')
        L.rules_load(); u8.in_dll(L, 'panel_right').value = 0x30
    def __getattr__(self, n):
        return (u16 if n in ('skate_x', 'random_at') else u8).in_dll(self.lib, n).value
    def array(self, n, size):
        return bytes((u8*size).in_dll(self.lib, n))

def take(o, m):
    """what the original keeps of a player between two lives, to `me`"""
    P = 0x7F2B - 0x80B7
    dig = lambda a: o[a] - 48
    for i in range(7): m.score[i] = dig(0x7E7B + i)
    m.place = o.w(0x80B7 + P); m.lives = o[0x80B9 + P]
    m.minutes, m.tens, m.seconds, m.tenths = (dig(0x80BA + P + i) for i in range(4))
    m.height = o[0x80BF + P]; m.spawn_state = o[0x80C2 + P]; m.spawn_wait = o[0x80C3 + P]; m.spawn = o[0x80C4 + P]
    for i in range(4): m.spawn_rec[i] = o[0x80C5 + P + i]
    for i in range(7): m.item[i] = o[0x80C9 + P + i]; m.got[i] = o[0x80D1 + P + i]
    m.cans = o[0x80D9 + P]; m.scrolled = o[0x80DA + P]

def state_original(o):
    dig = lambda a: o[a] - 48
    s = dict(x=o.w(0xAA72), y=o[0xAA71], speed=o[0x8088], going=o[0x80AA], facing=o[0x80A8], air=o[0x809F],
             kind=o[0x9B9A] if o[0x809F] else 0, hop=o[0x809E], duck=o[0x80A6], appear=o[0x80AD], back=o[0x80AE],
             ground=o[0x8086], scroll=o[0x8348], place=o.w(0x80B7), height=o[0x80BF],
             score=[dig(0x80AF + i) for i in range(7)], lives=o[0x80B9], time=[dig(0x80BA + i) for i in range(4)],
             cans=o[0x80D9], got=list(o[0x80D1:0x80D8]), spawn=(o[0x80C2], o[0x80C3], o[0x80C4]),
             random=o.w(0x81A0) & 0x7FF, spin=o[0xB962])
    s['bodies'] = [tuple(b) if b[0] else 0 for b in (o[0x6560 + 6*i:0x6566 + 6*i] for i in range(20))]
    s['things'] = o[0x7CFD:0x7CFD + 47*8]
    s['map'] = o[0x6700:0x7200]
    s['coins'] = [c[0] & 31 for c in (o[0x999C + 7*i:0x99A3 + 7*i] for i in range(10))]
    return s

def state_ours(u):
    m = u.me
    s = dict(x=u.skate_x, y=u.skate_y, speed=u.speed, going=u.going_left, facing=u.facing_left, air=u.air,
             kind=u.air_kind if u.air else 0, hop=u.hop, duck=u.ducking, appear=u.appearing, back=u.going_back,
             ground=u.grounded, scroll=u.scrolling, place=m.place, height=m.height, score=list(m.score),
             lives=m.lives, time=[m.minutes, m.tens, m.seconds, m.tenths], cans=m.cans, got=list(m.got),
             spawn=(m.spawn_state, m.spawn_wait, m.spawn), random=u.random_at, spin=u.spin_step)
    b = u.array('bodies', 120)
    s['bodies'] = [tuple(b[6*i:6*i + 6]) if b[6*i] else 0 for i in range(20)]
    s['things'] = u.array('things', 47*8)
    s['map'] = u.array('map', 2816)
    c = u.array('coins', 40)
    s['coins'] = [c[4*i] for i in range(10)]
    return s

def differences(a, b, frame):
    d = {k: (a[k], b[k]) for k in a if a[k] != b[k]}
    for k in ('things', 'map'):
        if k in d:
            d[k] = [(i // 8 if k == 'things' else i, i % 8 if k == 'things' else '', a[k][i], b[k][i])
                    for i in range(len(a[k])) if a[k][i] != b[k][i]][:6]
    if 'bodies' in d:
        d['bodies'] = [(i, x, y) for i, (x, y) in enumerate(zip(a['bodies'], b['bodies'])) if x != y]
    return d

SHORT = ('x', 'y', 'speed', 'going', 'facing', 'air', 'kind', 'hop', 'duck', 'appear', 'back', 'ground', 'scroll', 'place', 'spin')
RIGHT, LEFT, UP, DOWN, FIRE = 8, 16, 4, 2, 1

def driver(rng):
    """sticks of somebody who goes right most of the time"""
    while True:
        n = rng.randint(2, 14)
        s = rng.choice([RIGHT]*6 + [RIGHT | UP]*4 + [0, LEFT, DOWN, DOWN, RIGHT | FIRE, FIRE, DOWN | FIRE, UP, LEFT | UP])
        for _ in range(n):
            yield s

def main():
    level, seed, passes = (int(a) for a in (sys.argv[1:] + ['0', '1', '1500'][len(sys.argv) - 1:]))
    rng = random.Random(seed)
    o = Original(level); u = Ours(o.level_memory)
    pos = os.environ.get('PLACE')
    done = lives = 0; seen = set(); stick = driver(rng); trail = []
    o.to_life()
    if pos: o.place(int(pos), rng)
    while done < passes:
        take(o, u.me); lives += 1
        C.c_uint16.in_dll(u.lib, 'random_at').value = o.w(0x81A0) & 0x7FF
        C.c_uint8.in_dll(u.lib, 'push_backs').value = o[0x8F35]
        C.c_uint16.in_dll(u.lib, 'skate_x').value = o.w(0xAA72); C.c_uint8.in_dll(u.lib, 'skate_y').value = o[0xAA71]
        u.lib.rules_start()
        if not o.to_pass(): print('no first pass'); return 1
        d = differences(state_original(o), state_ours(u), 0)
        if d: print('level', level, 'seed', seed, 'start of life', lives, d); return 1
        while done < passes:
            s = next(stick); trail = (trail + [s])[-8:]
            r = o.step(s)
            if o.turned: C.c_uint8.in_dll(u.lib, 'spin').value = 1
            elif u.air and u.air_kind == 5: C.c_uint8.in_dll(u.lib, 'spin').value = 0
            u.lib.rules_pass(C.c_uint8(s)); done += 1
            did = u.pass_did
            seen.add(('kind', u.air_kind if u.air else -1)); seen |= {('sound', x) for x in u.array('sounds', 8)[:u.sound_count]}
            if r == DEAD:
                if not did & 0xC0 and o[0x80AE] >= 30:
                    # It went back 30 passes, found no ground, and waits for keys, again and again.
                    seen.add('stuck'); done = passes; break
                if not did & 0xC0:
                    print('level', level, 'seed', seed, 'pass', done, 'the original stops, ours does not', hex(o.pc), state_ours(u)); return 1
                seen.add(('end', did & 0xC0)); break
            if did & 0xC0:
                print('level', level, 'seed', seed, 'pass', done, 'ours stops', hex(did)); return 1
            a = state_original(o); d = differences(a, state_ours(u), o)
            if os.environ.get('TRACE'): print(done, s, {k: a[k] for k in SHORT})
            if d:
                print('level', level, 'seed', seed, 'pass', done, 'place', u.me.place, 'sticks', trail, d); return 1
        else:
            break
        if did & 0x80 or not o.to_life(): break
        if pos: o.place(int(pos), rng)
    print('level', level, 'seed', seed, 'same for', done, 'passes,', lives, 'lives, place', u.me.place, sorted(seen, key=str))
    return 0

if __name__ == '__main__':
    sys.exit(main())
