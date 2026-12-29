#!/usr/bin/env python3
"""Writes map.json, every part of the original, and gfx/pictures.json from it.

Code is an item for each run that dis.py reaches from the start.
"""
import json
import os

import dis
from orig import BASE, MEM, OFFSET, ROOT, SIZE, SRC

HERE = os.path.dirname(os.path.abspath(__file__))
items = []


def word(a):
    return MEM[a] | MEM[a + 1] << 8


def add(id_, kind, address, length, **more):
    items.append(dict({'id': id_, 'kind': kind, 'pieces': [{'file': 1, 'offset': SRC[address], 'length': length}],
                       'address': '0x%04X' % address}, **more))


def file_item(id_, offset, length, kind='tape'):
    items.append({'id': id_, 'kind': kind, 'pieces': [{'file': 1, 'offset': offset, 'length': length}]})


for n, (at, length) in enumerate(((0, 17), (21, 64), (89, 17), (110, 6912), (7026, 17), (7047, SIZE))):
    file_item('tape/start%d' % n, at, 3)
    if length == 17:
        file_item('tape/header%d' % n, at + 3, 17, 'header')
    elif length == 64:
        file_item('tape/loader', at + 3, 64, 'basic')
    elif length == 6912:
        file_item('loading/screen', at + 3, 6912, 'screen')
    file_item('tape/end%d' % n, at + 3 + length, 1)

add('left/screen', 'screen', 0x4000, 6912, used_by='nothing: the screen of the machine that saved the tape')
add('left/system', 'left', 0x5B00, 0x324, used_by='the printer buffer, system variables and the stack that starts the game')

# The tiles of the rooms: the attributes backwards, 6 bytes of cells, 8 bytes for each cell.
seen = {}
pictures = []
INKS = []
for t in list(range(0x5B)) + list(range(0x88, 0x98)):
    p = word(0xEB23 + 2 * t)
    if p in seen:
        continue
    seen[p] = t
    n = sum(bin(MEM[p + r]).count('1') for r in range(6))
    group = 'rooms' if t < 0x5B else 'frame'
    add('%s/t%02x' % (group, t), 'tile', p - n, 9 * n + 6, tile=t, cells=n, used_by='tile %d%s' % (t, '' if t < 0x5B else ', not in a room'))
    if n:
        pictures.append(('%s/t%02x' % (group, t), p + 6, 1, 8 * n))


def moving(id_, a, by, copies=4):
    add(id_, 'sprite', a, 48 * copies, width_bytes=3, height=16, copies=copies, used_by=by)
    pictures.append((id_, a, 3, 16))


moving('cast/pad', 0xAFC8, 'under BLOB when it flies, or alone in a room')
for n in range(4):
    moving('cast/shot%d' % n, 0xB088 + 48 * n, '0xCB2B: the shot from the pad', 1)
moving('cast/birth', 0xB148, 'where a creature will be')
moving('cast/guardian', 0xB208, '0x9FC0: the core')
moving('cast/pipe', 0xB2C8, '0x9F05: on a pipe')
for n in range(15):
    moving('cast/being%02d' % (n + 2), 0xB388 + 192 * n, '0x9DF0: creature %d' % (n + 2))
moving('cast/burst', 0xBEC8, 'the end of a creature, and of BLOB')
moving('cast/lift', 0xBF88, 'BLOB in a lift', 1)
for n in range(4):
    moving('cast/right%d' % n, 0xE074 + 192 * n, 'BLOB goes right')
for n in range(4):
    moving('cast/left%d' % n, 0xE374 + 192 * n, 'BLOB goes left')
for n in range(3):
    moving('cast/turn%d' % n, 0xE674 + 192 * n, 'BLOB turns')
moving('cast/bolt_r', 0xE8B4, 'the shot of BLOB')
moving('cast/bolt_l', 0xE974, 'the shot of BLOB')
add('cast/none', 'sprite', 0xDF40, 48, width_bytes=3, height=16, copies=1, used_by='no thing')
NAMES = ['atom%d' % n for n in range(9)] + ['card0', 'card1', 'card2', 'card4', 'card8', 'card_any', 'pass', 'key', 'power1', 'power3', 'power2',
         'steps', 'laser1', 'laser2', 'any', 'life', 'pyramid'] + ['thing%d' % n for n in range(9)]
for n, name in enumerate(NAMES):
    add('things/' + name, 'cells', 0x9088 + 32 * n, 32, width=2, height=2, used_by='thing %d' % n)
    pictures.append(('things/' + name, 0x9088 + 32 * n, 1, 32))
for n in range(8):
    name = 'bits/step%d' % n if n < 4 else 'bits/zap%d' % n
    add(name, 'cells', 0xDC55 + 16 * n, 16, width=2, height=1, used_by='a part of a platform' if n < 4 else 'a zapper')
    pictures.append((name, 0xDC55 + 16 * n, 1, 16))
add('font/letters', 'glyphs', 0xADDC, 0x1E8, width_bytes=1, height=8, count=61, used_by='the ROM, from CHARS 0xACD4: from ! on')
add('font/signs', 'glyphs', 0x5E71, 8, width_bytes=1, height=8, count=1, used_by='character 144 in the menu')
pictures.append(('font/letters', 0xADDC, 1, 488))
pictures.append(('font/signs', 0x5E71, 1, 8))

# Tables.
for id_, a, n, by in (
        ('room_blocks', 0x7530, 6144, '0xA80A: 512 rooms of 4 x 3 blocks'), ('block_tiles', 0x9840, 1024, '0xA8D3: 2 x 2 tiles'),
        ('tile_kinds', 0x9740, 0x5B, '0xA90F'), ('tile_places', 0xEB23, 0xB6, '0xEA65: a pointer for each tile'),
        ('tile_places_more', 0xEB23 + 0x110, 0x20, 'tiles 136 to 151'),
        ('voices', 0xA607, 64, '0xA5DE: the sounds during play'), ('noises', 0xD839, 120, '0xD7C0: the sounds that stop the game'),
        ('fall', 0xC751, 16, '0xC749: how far BLOB falls in a pass'), ('gifts', 0xCCBC, 16, '0xCC9A'), ('ways', 0xA2B9, 8, 'eight directions'),
        ('guards', 0x9FB2, 14, '0x9F80: where the guardians are'), ('guard', 0x9FC0, 19, '0x9FA0: what they are'),
        ('nobody', 0x9FEA, 5, '0x9FD8'), ('ports', 0xD036, 105, 'names and rooms of the teleports'), ('doors', 0x95F0, 16, 'rooms with a door'),
        ('notes', 0xDA70, 62, '0xD9E8: periods of the music'), ('tunes', 0x65F6, 10, 'five tunes'), ('scores', 0x64FA, 80, '0x6567: the best eight'),
        ('item_rooms', 0x5E2C, 36, '0x63DF: two rooms for each thing'), ('key_rooms', 0x5E50, 8, '0x637B: four rooms for the pass and the key'),
        ('keys', 0x5E5C, 21, 'the keys of each control'), ('key_names', 0x60E1, 40, '0x6197: the keys to choose from'),
        ('key_codes', 0x62D3, 40, '0x6307'), ('key_places', 0x62FB, 12, '0x6322: where the port numbers are in the code'),
        ('key_letters', 0xD5A0, 40, '0xD5C8'), ('corners', 0x6661, 12, '0x664D: the corners of the frame'), ('zaps', 0xA6BD, 4, '0xA6B0'),
        ('start', 0x6343, 14, '0x6351: what the state is at the start'), ('pad_looks', 0xCA0B, 10, '0xCA00'), ('shot_looks', 0xCB2B, 8, '0xCB20'),
        ('burst', 0xC498, 17, '0xC3EF'), ('hidden', 0xA4A7, 10, '0xA494')):
    add('table/' + id_, 'table', a, n, used_by=by)
for n in range(5):
    a = word(0x65F6 + 2 * n)
    add('tune/%d' % (n + 1), 'tune', a, MEM.index(0, a + 1) + 1 - a, used_by='0xD9DE')

# What the program has in its own memory, as it was when the tape was made.
for id_, a, n in (('beings_before', 0x959C, 84), ('items', 0x94E8, 180), ('rooms_seen', 0xA350, 128), ('room', 0x9600, 0x140), ('beings', 0xDD18, 0xC6),
                  ('steps', 0xDBB9, 51), ('game', 0xD2BE, 50), ('random', 0xDAC0, 6), ('visit', 0x9C40, 7)):
    add('state/' + id_, 'state', a, n)

add('table/lines', 'table', 0xDDDE, 354, used_by='0xDFFC: the address of each line of the screen')
for a, n in ((0x5E58, 4), (0x5E79, 8), (0x6109, 40), (0x6230, 3), (0x629C, 1), (0x6488, 2), (0x654A, 1), (0x9DB9, 9), (0x9F04, 1), (0xA017, 4),
             (0xA41B, 8), (0xA7EC, 16), (0xAA9F, 1), (0xC4A9, 2), (0xC6FF, 1), (0xCCEA, 7), (0xD031, 5), (0xD3BE, 3), (0xD3DD, 2), (0xD413, 12),
             (0xD589, 1), (0xD59F, 1), (0xD5F4, 9), (0xD6B7, 3), (0xD7BD, 3), (0xDA6F, 1), (0xDB19, 11), (0xE071, 3)):
    add('state/%04x' % a, 'state', a, n)
for a, n, what in ((0x69D6, 6, 'filler'), (0x6A86, 30, 'notes that no tune has'), (0x74F1, 13, 'filler'), (0x752F, 1, 'filler'), (0x9081, 7, 'filler'),
                   (0x979B, 165, 'kinds for tiles that are not there'), (0xA34D, 3, 'filler'), (0xA3D0, 64, 'filler'), (0xABFA, 482, 'filler'),
                   (0xAFC4, 4, 'filler'), (0xC34B, 5, 'filler'), (0xDAAE, 18, 'text of the assembler'),
                   (0xDC43, 18, 'filler'), (0xDCD5, 17, 'filler'), (0xEA34, 49, 'filler'), (0xEB1E, 5, 'filler'), (0xEBD9, 90, 'places of tiles 91 to 135, all the same'),
                   (0xEC53, 101, 'filler'), (0xFFED, 19, 'the characters that the machine had here')):
    add('unused/%04x' % a, 'left', a, n, used_by='nothing: ' + what)

taken = [False] * 65536
for it in items:
    if 'address' in it:
        a = int(it['address'], 16)
        for k in range(a, a + it['pieces'][0]['length']):
            taken[k] = True
code, _, _ = dis.trace(dis.entries())
run = None
for pc in sorted(code) + [None]:
    if run and (pc is None or pc != run[1]):
        add('code/%04x' % run[0], 'code', run[0], run[1] - run[0])
        run = None
    if pc is not None:
        run = [run[0] if run else pc, pc + code[pc][0]]
# The texts are in the code, after each CALL of the printer.
for pc in sorted(code):
    if MEM[pc] == 0xCD and word(pc + 1) == dis.PRINT:
        end = MEM.index(0xFF, pc + 3) + 1
        add('text/%04x' % (pc + 3), 'text', pc + 3, end - pc - 3, used_by='0x%04X' % pc)

items.sort(key=lambda i: i['pieces'][0]['offset'])
with open(os.path.join(HERE, 'map.json'), 'w') as f:
    f.write('[\n' + ',\n'.join(json.dumps(i) for i in items) + '\n]\n')

# --- gfx/pictures.json ---
SETS = {'rooms': 'world', 'frame': 'world', 'font': 'world', 'cast': 'cast', 'things': 'cast', 'bits': 'cast'}
PAGES = [('planet', ['rooms', 'frame', 'font'], 56, 10), ('moving', ['cast', 'things', 'bits'], 66, 4)]


def entry(p):
    id_, a, w, h = p
    return {'id': id_, 'region': 'game', 'address': '0x%04X' % a, 'kind': 'bitmap', 'width_bytes': w, 'height': h, 'sets': [SETS[id_.split('/')[0]]]}


out = {'regions': [{'name': 'game', 'page': 50, 'first': '0x4000', 'pieces': [{'file': 1, 'offset': OFFSET, 'length': SIZE}]}],
       'groups': [{'name': n, 'region': 'game', 'page': p, 'pages': k, 'pictures': g} for n, g, p, k in PAGES],
       'sets': [{'name': 'world', 'first': 0, 'count': 256}, {'name': 'cast', 'first': 0, 'count': 256}],
       'pictures': [entry(p) for p in pictures], 'data': []}
with open(os.path.join(ROOT, 'gfx', 'pictures.json'), 'w') as f:
    f.write('{\n')
    keys = list(out)
    for k in keys:
        f.write(' "%s": [\n  %s\n ]%s\n' % (k, ',\n  '.join(json.dumps(x) for x in out[k]), ',' if k != keys[-1] else ''))
    f.write('}\n')
