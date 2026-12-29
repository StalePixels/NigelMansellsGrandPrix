#!/usr/bin/env python3
"""Paints the dashboard over the original's, by the colours that each of its cells has."""
from paint import pixels, save
from orig import view

P = pixels(3, 0xC000, 32, 111)
M = view(3)[0]
G, S, R, N, A, B = 64, 72, 80, 88, 96, 104   # grey, steel, red, green, amber, blue


def ink_paper(x, y):
    a = M[0xCDE0 + (y + 1) // 8 * 32 + x // 8]
    return a & 7, a >> 3 & 7


def edge(x, y):
    """The first pixel of the panel in this row, from the left."""
    return max(0, 54 - y)


def steel(x, y):
    """The panel: brushed metal, lit from above, with a bright edge."""
    e = edge(x, y)
    near = min(x, 255 - x) - e
    if near < 1:
        return S + 6
    if near < 2:
        return S + 5
    v = 4.4 - y / 26
    if y < 3:
        v = 6 - y
    v += ((x * 7 + y * 131) % 13 < 2 and y & 1) * 0.6
    return S + max(1, min(6, int(v + 0.5)))


def dial(x, y):
    """The rev counter. Its middle is at 128, 23."""
    return ((x - 128) ** 2 + (y - 23) ** 2) ** 0.5


def paint(x, y):
    bit = P[y][x]
    ink, paper = ink_paper(x, y)
    c = ink if bit else paper
    # The mirrors. Their glass is drawn by the program.
    if y < 23 and (x < 34 or x >= 222):
        u = x if x < 128 else 255 - x
        if c == 4 and 7 <= y and (u >= 31 or y >= 20 or bit):
            return S + 6 if u >= 31 else S + 4
        if y < 7 and c == 5:
            return S + 5 - y // 2
        if u < edge(x, y):
            return G + 1 if (x + y) % 9 == 0 else G
    if y < 48 and min(x, 255 - x) < edge(x, y):
        return G
    # The dial: glass, numbers, and the red part.
    if dial(x, y) < 21.5 and 107 <= x <= 149 and y < 44:
        d = dial(x, y)
        if d > 20:
            return G + (6 if x + y < 151 else 3)
        if c == 2:
            return R + (3 if d > 12 else 2)
        if c == 0:
            return G + (1 if x + y < 140 and d > 14 else 0)
        if d < 3:
            return G + 5 if d > 1.5 else G + 7
        return G + 7
    # The bars.
    if c in (0, 2) and 8 <= y <= 45 and y % 15 in (9, 10, 11, 12, 13) and (56 <= x <= 102 or 152 <= x <= 198):
        top = y % 15 == 9
        return (R + 1 if top else R + 2) if c == 2 else G + (1 if top else 0)
    # The lamps.
    for n, (lx, ly) in enumerate(((45, 26), (210, 26), (210, 41), (45, 41))):
        if (x - lx) ** 2 + (y - ly) ** 2 <= 9 and c not in (5, 0):
            return 160 + n
        if (x - lx) ** 2 + (y - ly) ** 2 <= 16 and y >= ly - 3:
            return G + (2 if x + y < lx + ly else 5) if c == 5 else steel(x, y)
    # The computer.
    if 52 <= y <= 95 and 29 <= x <= 226:
        if x < 31 or x > 225 or y < 54:
            return G + (4 if y < 53 or x < 30 else 2)
        if y < 62:
            return G + 7 if c == 7 else R + (4 if y < 57 else 3) if c == 2 else G
        if 80 <= x < 112 or 176 <= x < 208:
            if c in (0, 2) or not bit:
                return G
            return G + 2 if P[y][x + 1 if x < 208 else x] and P[y][x - 1] else G + 6
        if c == 0:
            return G
        if c == 2:
            return A + (5 if y % 8 < 4 else 4)
        if c == 7:
            return G + 6
        return B + (1 if y % 8 else 0)
    # The gear lever.
    if x >= 228 and 54 <= y < 95:
        if c == 5:
            return steel(x, y)
        gx, gy = (x - 230) // 8, y
        if y >= 63 and y <= 88:
            if ink != 5 or c == 2 or c == 0:
                col = min(2, max(0, (x - 230) // 8))
                if y < 71:
                    return 164 + 1 + 2 * col
                if 79 <= y <= 86:
                    return 164 + 2 + 2 * col
                return G if x >= 240 or y > 86 else 164
        return S + 7
    # The turbo wheel.
    if x < 28 and 70 <= y <= 88:
        if c == 2:
            return R + (5 if (x + y) % 3 else 4)
        return steel(x, y)
    # The radio.
    if y >= 95:
        if c == 2:
            return R + (4 if y < 99 else 3)
        if c == 7:
            return G + 7
        return G
    if c == 5:
        return steel(x, y)
    return S + 7 if c in (0, 2) else {2: R + 4, 1: B + 2, 7: G + 7}.get(c, G)


save('dash/picture', [[paint(x, y) for x in range(256)] for y in range(111)], 'race')
