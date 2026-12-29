#!/usr/bin/env python3
"""Paints the loading screen."""
from PIL import Image

from colours import CLEAR, rgb
from paint import ROOT

import os
import sys
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
from orig import DSK, place

S = bytes(DSK[place(0x1200 + n)] for n in range(6144))
P = [[S[(y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2 | x >> 3] >> (7 - (x & 7)) & 1 for x in range(256)] for y in range(192)]
INK = ['000', '001', '002', '012', '013', '023', '102', '103', '203', '204', '303', '403', '413', '512', '522', '622', '631', '731', '741', '751',
       '777', '667', '556', '445', '334', '223', '112', '111',
       '037', '136', '247', '457', '677', '012', '023', '034',
       '700', '710', '720', '730', '740', '750', '760', '772', '500', '400', '300', '200',
       '057', '047', '167', '377', '757', '747', '636', '525', '030', '141', '262', '222', '333', '444', '555']
C = {c: n for n, c in enumerate(INK)}


def row_of(y, first, last, colours):
    n = (y - first) * len(colours) // (last - first + 1)
    return C[colours[max(0, min(len(colours) - 1, n))]]


def sky(x, y):
    """A dusk behind the words, over a dark track."""
    if y < 62:
        return row_of(y, 0, 61, ['001', '001', '001', '002', '002', '012', '012', '102'])
    if y < 100:
        v = row_of(y, 62, 99, ['102', '103', '203', '303', '403', '413', '512', '522', '622', '631', '731'])
        return v
    if y < 103:
        return C['777'] if (x // 6 + (y - 100) // 2) % 2 else C['700']
    return row_of(y, 103, 191, ['222', '111', '111', '111', '000', '000', '000'])


def shade(x, y):
    if y < 34:
        return row_of(y, 14, 30, ['777', '677', '457', '247', '136', '037'])
    if y < 70:
        return row_of(y, 40, 65, ['772', '760', '750', '740', '730', '720', '710', '700', '500'])
    if y < 102:                             # the car
        if y >= 88 and (126 <= x <= 136 or x >= 148):
            return C['555'] if y < 92 else C['333']
        if y < 85 and 128 <= x <= 155:
            return C['777']
        return C['760'] if y < 91 else C['777'] if y < 93 else C['037']
    if y < 124:
        return row_of(y, 112, 121, ['772', '760', '750', '740', '730'])
    if y < 137:
        return C['777']
    if y < 160:
        return row_of(y, 144, 158, ['377', '167', '057', '047', '037'])
    if x < 114:
        return row_of(y, 166, 182, ['757', '747', '636', '757', '747', '525'])
    return row_of(y, 166, 182, ['772', '750', '740', '760', '750', '730'])


out = [[shade(x, y) if P[y][x] else sky(x, y) for x in range(256)] for y in range(192)]
# A dark line under and beside each letter, and the inside of the car.
for y in range(191):
    for x in range(1, 256):
        if not P[y][x] and (P[y - 1][x] or P[y][x - 1] or P[y - 1][x - 1]) and not 100 <= y < 103:
            out[y][x] = C['000']
for y in range(78, 100):
    on = [x for x in range(92, 164) if P[y][x]]
    if on:
        for x in range(min(on), max(on)):
            if not P[y][x]:
                out[y][x] = C['111'] if y > 88 else C['000']
im = Image.new('P', (256, 192))
pal = [v for c in INK for v in rgb(c)] + [0] * (3 * (256 - len(INK)))
pal[3 * CLEAR:3 * CLEAR + 3] = rgb('707')
im.putpalette(pal)
im.putdata([v for r in out for v in r])
im.save(os.path.join(ROOT, 'art', 'loading', 'screen.png'))
