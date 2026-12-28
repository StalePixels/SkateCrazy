#!/usr/bin/env python3
"""Writes gfx/pictures.json: the regions, the groups and the pictures of the game,
from the original's own tables.  usage: tools/map/tables.py"""
import json
import os
from original import BLOCKS, BODIES, FIGURES, FONT, ROOT, THINGS, TILES, Memory, entries

# The pages of src/game/pages.h.
REGIONS = {'main': 48, 'figures': 51, 'font': 52, 'sound': 53, 'icons': 52,
           'set': 54, 'map': 55, 'ending': 54}
# Tiles that are sprites too: what a player collects, the marks, the ball and
# the can. They are the same in all levels.
ICONS = [0x03, 0x4E, 0x31, 0x38, 0x4C, 0x4B, 0x4D, 0x04, 0x43, 0x05, 0x4F]
FIGURE_NAMES = {0x00: 'skate0', 0x01: 'skate0m', 0x02: 'skate2', 0x03: 'skate2m', 0x04: 'skate4', 0x05: 'skate4m',
                0x06: 'skate6', 0x07: 'skate7', 0x08: 'trip8', 0x09: 'trip9', 0x0A: 'spinA', 0x0B: 'hopB', 0x0C: 'fallC',
                0x0D: 'fallD', 0x0E: 'spinE', 0x0F: 'duckF', 0x10: 'throw10', 0x1F: 'spin1F', 0x20: 'spin20',
                0x11: 'coin10', 0x12: 'coin100', 0x13: 'coin500', 0x14: 'coin1000', 0x15: 'coinm',
                0x16: 'star16', 0x17: 'star17', 0x18: 'star18', 0x19: 'smoke19', 0x1A: 'smoke1A', 0x1B: 'smoke1B',
                0x1C: 'smoke1C', 0x1D: 'smoke1D', 0x1E: 'smoke1E', 0x21: 'logo'}
UNUSED = {0x01, 0x03, 0x05, 0x15, 0x16, 0x17, 0x18, 0x1A, 0x1C, 0x1E}     # masks, and pictures that nothing shows


def region(name, block, page):
    at, first, n = BLOCKS[block]
    return {'name': name, 'page': page, 'first': '0x%04X' % first, 'pieces': [{'file': 1, 'offset': at, 'length': n}]}


def picture(name, reg, address, wide, high, sets):
    return {'id': name, 'region': reg, 'address': '0x%04X' % address, 'kind': 'bitmap',
            'width_bytes': wide, 'height': high, 'sets': sets}


def main():
    m = Memory(1)
    regions = [region('main', 'main', REGIONS['main']), region('figures', 'figures', REGIONS['figures']),
               region('font', 'font', REGIONS['font']), region('sound', 'sound', REGIONS['sound'])]
    groups = [{'name': n, 'region': n, 'page': 48, 'pages': 0, 'pictures': []} for n in ('main', 'sound')]
    pictures = []

    groups.append({'name': 'font', 'region': 'font', 'page': 56, 'pages': 1, 'pictures': ['font']})
    for i, n in enumerate(('letters', 'digits', 'small')):
        a = FONT + m.word(FONT + 4 + 2*i)
        pictures.append(picture('font/' + n, 'font', a + 4, m[a], m[a + 1], ['world']))

    tiles = entries(m, TILES, True)
    regions.append({'name': 'icons', 'page': REGIONS['icons'], 'first': '0x0000',
                    'pieces': [{'file': 1, 'offset': m.where(tiles[t][1]), 'length': 32} for t in ICONS]})
    groups.append({'name': 'icons', 'region': 'icons', 'page': 57, 'pages': 1, 'pictures': ['icons']})
    for i, t in enumerate(ICONS):
        pictures.append(picture('icons/t%02X' % t, 'icons', 32*i, 2, 16, ['sprites']))

    groups.append({'name': 'figures', 'region': 'figures', 'page': 58, 'pages': 4, 'pictures': ['figures']})
    for i, (h, a, wide, high, c) in enumerate(entries(m, FIGURES, False)):
        if i not in UNUSED:
            pictures.append(picture('figures/' + FIGURE_NAMES[i], 'figures', a, wide, high,
                                    ['world'] if i == 0x21 else ['sprites']))

    for lv in (1, 2, 3, 4):
        m = Memory(lv)
        s, g = 'set%d' % lv, 'level%d' % lv
        regions += [region(s, s, REGIONS['set']), region('map%d' % lv, 'map%d' % lv, REGIONS['map'])]
        groups.append({'name': g, 'region': s, 'page': 62, 'pages': 5, 'pictures': [g, 'things%d' % lv, 'bodies%d' % lv]})
        groups.append({'name': 'map%d' % lv, 'region': 'map%d' % lv, 'page': 48, 'pages': 0, 'pictures': []})
        for i, (h, a, wide, high, c) in enumerate(entries(m, TILES, True)):
            if i and i != 0x50:
                pictures.append(picture('%s/t%02X' % (g, i), s, a, wide, high, ['world']))
        for i, (h, a, wide, high, c) in enumerate(entries(m, THINGS, True)):
            pictures.append(picture('things%d/k%X' % (lv, i), s, a, wide, high, ['sprites']))
        for i, (h, a, wide, high, c) in enumerate(entries(m, BODIES, False)):
            if i in (1, 3, 5, 7, 8):
                pictures.append(picture('bodies%d/b%d' % (lv, i), s, a, wide, high, ['sprites']))

    regions.append(region('ending', 'ending', REGIONS['ending']))
    groups.append({'name': 'ending', 'region': 'ending', 'page': 62, 'pages': 6, 'pictures': ['ending']})
    pictures.append({'id': 'ending/screen', 'region': 'ending', 'address': '0x4000', 'kind': 'screen', 'sets': ['ending']})

    sets = [{'name': 'world', 'first': 0, 'count': 128}, {'name': 'sprites', 'first': 0, 'count': 256},
            {'name': 'ending', 'first': 0, 'count': 256}]
    row = lambda x: '  ' + json.dumps(x)
    with open(os.path.join(ROOT, 'gfx/pictures.json'), 'w') as f:
        f.write('{\n "regions": [\n%s\n ],\n "groups": [\n%s\n ],\n "sets": [\n%s\n ],\n "pictures": [\n%s\n ],\n "data": []\n}\n'
                % tuple(',\n'.join(row(x) for x in v) for v in (regions, groups, sets, pictures)))
    print(len(pictures), 'pictures')


if __name__ == '__main__':
    main()
