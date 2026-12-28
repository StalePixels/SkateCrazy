#!/usr/bin/env python3
"""Decodes every item of map.json from the player's own tape file, and checks the
map: that each item is inside the file, that no two items have a byte in common,
and that each pointer in the original's tables leads to an item. It writes the
pictures, the courses and the sounds to build/map/check, and lists the bytes that
are in no item.  usage: tools/map/check.py [FOLDER]"""
import json
import os
import struct
import sys
import zlib

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from original import FONT, HERE, ROOT, Memory, tape  # noqa: E402


def png(path, rows):
    raw = b''.join(b'\0' + bytes(r) for r in rows)
    chunk = lambda k, d: struct.pack('>I', len(d)) + k + d + struct.pack('>I', zlib.crc32(k + d))
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'wb') as f:
        f.write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', len(rows[0]), len(rows), 8, 0, 0, 0, 0))
                + chunk(b'IDAT', zlib.compress(raw)) + chunk(b'IEND', b''))


def bitmap(d, wide):
    return [[255 if b >> (7 - i) & 1 else 0 for b in d[y:y + wide] for i in range(8)] for y in range(0, len(d), wide)]


def course(d):
    """the columns: [(place, codes)]"""
    at, high, out = 0, 0, []
    while d[at] != 0xFE:
        if d[at] == 0xFF:
            high = d[at + 1] & 15
            at += 4
            continue
        out.append((at, d[at:at + high + 1]))
        at += high + 1
    if at != len(d) - 1:
        raise ValueError('the course ends at %d of %d' % (at, len(d)))
    return out


def main():
    out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, 'build/map/check')
    data = tape()
    with open(os.path.join(HERE, 'map.json')) as f:
        items = json.load(f)
    owner, wrong, by_id = [None]*len(data), [], {}
    for i in items:
        by_id[i['id']] = i
        d = b''
        for p in i['pieces']:
            a, n = p['offset'], p['length']
            if a < 0 or n < 1 or a + n > len(data): wrong.append('%s is outside the file' % i['id']); continue
            for k in range(a, a + n):
                if owner[k]: wrong.append('%s and %s share byte %d' % (i['id'], owner[k], k)); break
                owner[k] = i['id']
            d += data[a:a + n]
        i['data'] = d
        path = os.path.join(out, i['id'])
        if i['kind'] == 'bitmap':
            if len(d) != i['width_bytes']*i['height']: wrong.append('%s: size' % i['id'])
            else: png(path + '.png', bitmap(d, i['width_bytes']))
        elif i['kind'] == 'screen':
            rows = [d[(y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2:][:32] for y in range(192)]
            png(path + '.png', bitmap(b''.join(rows), 32))
    # each entry of each set of pictures leads to a head, and each colour offset to colours
    heads = {}
    for i in items:
        if i['kind'] in ('head', 'colours'): heads[(i['kind'], i['pieces'][0]['offset'])] = i['id']
    for i in items:
        if i['kind'] != 'offsets': continue
        base = i['pieces'][0]['offset']; d = i['data']; step = 4 if i['colours'] else 2
        for n in range(i['count']):
            o = d[4 + n*step] | d[5 + n*step] << 8
            if ('head', base + o) not in heads: wrong.append('%s: entry %d leads to no picture' % (i['id'], n))
            if i['colours'] and ('colours', base + (d[6 + n*step] | d[7 + n*step] << 8)) not in heads:
                wrong.append('%s: entry %d leads to no colours' % (i['id'], n))
    # the courses: tiles, things and starts of falls that exist
    for lv in (1, 2, 3, 4):
        try: columns = course(by_id['map%d/course' % lv]['data'])
        except ValueError as e: wrong.append('map%d: %s' % (lv, e)); continue
        for at, codes in columns:
            for c in codes:
                if c & 0x7F < 0x50 and 'level%d/t%02X' % (lv, c & 0x7F) not in by_id: wrong.append('map%d: no tile %02X' % (lv, c))
                if 0x50 <= c < 0x80 and c - 0x50 > 46: wrong.append('map%d: no thing %02X' % (lv, c))
                if c >= 0xD0 and c - 0xD0 > 9: wrong.append('map%d: no fall %02X' % (lv, c))
        print('level %d: %d columns' % (lv, len(columns)))
    # the sounds: each stream ends inside the block
    s = by_id['sound/streams']
    ends = set()
    for n in range(8):
        a = (s['data'][2*n] | s['data'][2*n + 1] << 8) - int(s['address'], 16); k = a
        while k < len(s['data']) and s['data'][k]: k += 2
        if not 16 <= a < len(s['data']) or k >= len(s['data']): wrong.append('sound %d does not end' % n)
        print('sound %d: %d fiftieths of a second' % (n, (k - a)//2)); ends.add(k)
    # what nothing names
    m = Memory(1)
    k = 0
    print('in no item:')
    while k < len(data):
        if owner[k]: k += 1; continue
        a = k
        while k < len(data) and not owner[k]: k += 1
        zero = not any(data[a:k])
        place = next(('0x%04X' % (f + a - at) for f, n, at in list(m.place.values()) if at <= a < at + n), '')
        print('  %d:%d %s%s' % (a, k - a, place, ' zeros' if zero else ''))
    for w in wrong: print('WRONG', w)
    print('%d items, %d wrong' % (len(items), len(wrong)))
    sys.exit(bool(wrong))


if __name__ == '__main__':
    main()
