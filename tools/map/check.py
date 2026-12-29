#!/usr/bin/env python3
"""Checks tools/map/map.json against the original: every item is in the file, no two items share a byte, every pointer of
a table leads to an item of its size, and the runs of the road end where they must. It writes the pictures to build/map/.
Then it lists the bytes of the file that no item has."""
import json
import os
import sys

from PIL import Image

from orig import DSK, OUT, PARTS, ROOT, place, view
from shapes import LINES, outlines, row, shapes, word

ITEMS = json.load(open(os.path.join(ROOT, 'tools', 'map', 'map.json')))
errors, owner = [], {}
for it in ITEMS:
    for p in it['pieces']:
        if p['offset'] < 0 or p['offset'] + p['length'] > len(DSK):
            errors.append('%s is outside the file' % it['id'])
        for n in range(p['offset'], p['offset'] + p['length']):
            if n in owner:
                errors.append('%s and %s share the byte at %d' % (it['id'], owner[n], n))
                break
            owner[n] = it['id']
at = {(it['bank'], int(it['address'], 16)): it for it in ITEMS if 'bank' in it}
length = {it['id']: sum(p['length'] for p in it['pieces']) for it in ITEMS}


def leads(what, bank, a, n):
    it = at.get((bank, a))
    if not it or length[it['id']] != n:
        errors.append('%s leads to %04x, which is no item of %d bytes' % (what, a, n))


for name, a, w, h, *_ in shapes():
    leads(name, 0, a, w * h)
for a, n in outlines():
    leads('an outline', 0, a, n)
first, last = int(at[0, 0xC000]['address'], 16), 0xC000 + length['road/rows']
for s in range(4):
    for p in range(4):
        for n in range(48):
            a, end = 0xC000 + word(LINES + 0x180 * s + 0x60 * p + 2 * n), row(s, p, n)[1]
            if a < first or end > last:
                errors.append('row %d of phase %d and shift %d is outside road/rows' % (n, p, s))
for n in range(16):
    a = 256 * view(0)[0][0x7ADD + 2 * n] + view(0)[0][0x7ADC + 2 * n]
    leads('the horizon of circuit %d' % n, 4, a, 1024)
    a = word(0x7AAC + 2 * n)
    if view(0)[0][a - 1] != 0xFF and n:
        errors.append('course %d does not start after an end mark' % n)

os.makedirs(OUT, exist_ok=True)
for it in ITEMS:
    if it['kind'] in ('bitmap', 'plain', 'font'):
        data = b''.join(DSK[p['offset']:p['offset'] + p['length']] for p in it['pieces'])
        w = it.get('width_bytes', 1)
        im = Image.frombytes('1', (8 * w, len(data) // w), data)
        im.save(os.path.join(OUT, it['id'].replace('/', '_') + '.png'))
    if it['kind'] == 'text':
        data = b''.join(DSK[p['offset']:p['offset'] + p['length']] for p in it['pieces'])
        open(os.path.join(OUT, it['id'].replace('/', '_') + '.txt'), 'w').write(
            ''.join(chr(c) if 32 <= c < 127 else '\n' if c in (0, 255) else '.' for c in data))
print('%d items, %d bytes' % (len(ITEMS), len(owner)))

known = {}
for a, n, bank, to in PARTS:
    for k in range(n):
        x = to + k
        known[place(a + k)] = (bank if x < 0x4000 else 2, (0xC000 if bank in (0, 1, 3, 4, 6) else 0x4000) + x)
run = None
for p in range(len(DSK) + 1):
    free = p < len(DSK) and p not in owner
    if free and run is None:
        run = p
    if run is not None and (not free or (p in known) != (run in known)):
        d = DSK[run:p]
        where = 'bank %d %04x' % known[run] if run in known else ''
        print('no item: %6d %5d %s %s' % (run, p - run, where, 'all %02X' % d[0] if len(set(d)) == 1 else d[:24].hex()))
        run = p if free else None
for e in errors[:30]:
    print('ERROR', e)
sys.exit(bool(errors))
