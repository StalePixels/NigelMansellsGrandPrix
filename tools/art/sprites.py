#!/usr/bin/env python3
"""Paints the cars and the signs over the original's. One picture is one group of 16 colours."""
from colours import CLEAR
from paint import pixels, save
from shapes import outline, shapes

# Colours of a car, in its group.
BLACK, DARK, TYRE, TYRE2, GREY, SILVER, WHITE = 0, 1, 2, 4, 5, 6, 7
BODY = 8                                    # five, from dark to light
RED, LAMP, GLOW = 13, 14, 15


def tyre(p, o, x, y):
    """The original draws rubber as a chess board. This says how much of one is round a pixel."""
    n = k = 0
    for dy in range(-2, 3):
        for dx in range(-2, 3):
            a, b, c = (x + dx, y + dy), (x + dx + 1, y + dy), (x + dx, y + dy + 1)
            for d in (b, c):
                if all(0 <= q[1] < len(p) and q[0] in o[q[1]] and 0 <= q[0] < len(p[0]) for q in (a, d)):
                    n += 1
                    k += p[a[1]][a[0]] != p[d[1]][d[0]]
    return n and k / n > 0.72


def paint_car(shape, own):
    name, a, w, h, *_ = shape
    p, o = pixels(0, a, w, h), outline(shape)
    out = [[CLEAR] * (8 * w) for _ in range(h)]
    lower = h - 1
    side = name in ('own/spin1', 'own/spin5')
    front = name in ('own/spin2', 'own/spin3', 'own/spin4')
    for y in range(h):
        t = y / h
        for x in range(8 * w):
            if x not in o[y]:
                continue
            bit = p[y][x]
            if tyre(p, o, x, y) and t > 0.2 and h > 3:
                # Rubber, lit on its upper part.
                v = TYRE2 if 0.38 < t < 0.55 and bit else TYRE if t < 0.86 else DARK
                if x - 1 not in o[y] or x + 1 not in o[y] or y == lower:
                    v = BLACK
                out[y][x] = v
                continue
            if not bit:
                v = BLACK
                if own and 0 < t < 0.28 and not side and not front and 'spin' not in name and x + 1 in o[y] and x - 1 in o[y] and \
                        p[y][max(0, x - 4):x + 5].count(1) >= 4 and 0 < y < 5:
                    v = LAMP                # the letters on the wing
                out[y][x] = v
                continue
            if t < 0.28:
                v = WHITE if own else BODY + (4 if y == 0 else 3)
            elif t < 0.36:
                v = BODY + (3 if own else 2)
            elif t < 0.5:
                v = SILVER if (x + y) % 5 else GREY
            elif t < 0.62:
                v = BODY + (3 if t < 0.56 else 2)
            elif t < 0.74:
                v = BODY + (1 if own else 1)
            else:
                v = SILVER if t < 0.86 else GREY
            if side or front or name in ('own/spin0', 'own/spin6'):
                v = WHITE if t < 0.2 else BODY + 3 if t < 0.5 else WHITE if t < 0.6 else BODY + 1
            out[y][x] = v
    # The rain lamp, in the middle of the gearbox.
    if h >= 8 and not side and not front and 'spin' not in name:
        wing = [x for x in range(8 * w) if p[0][x] and x in o[0]]
        if wing:
            c = (max(wing) - min(wing)) // 2 + min(wing)
            y = int(h * 0.7)
            for x in range(c, c + 2):
                if x in o[y]:
                    out[y][x] = LAMP
                    if h > 12:
                        out[y - 1][x] = GLOW
    return out


# Colours of a sign: board, letters, frame, posts.
SIGNS = [(6, 8, 1), (14, 6, 2), (12, 6, 11), (6, 12, 1), (6, 8, 1)]


def paint_sign(shape):
    name, a, w, h, *_ = shape
    p, o = pixels(0, a, w, h), outline(shape)
    kind = int(name[10])
    board, letter, frame = SIGNS[kind]
    out = [[CLEAR] * (8 * w) for _ in range(h)]
    wide = [y for y in range(h) if len(o[y]) > 0.55 * max(len(r) for r in o)]
    top, low = min(wide), max(wide)
    for y in range(h):
        left, right = (min(o[y]), max(o[y])) if o[y] else (0, 0)
        for x in o[y]:
            if x >= 8 * w:
                continue
            bit = p[y][x]
            if y < top or y > low:
                v = 5 if bit else 1
            elif x in (left, right) or y in (top, low):
                v = frame if h > 5 else board
            elif bit:
                v = board + (0 if kind != 1 else (y - top) * 2 < low - top)
            else:
                v = letter
                if kind == 3 and 8 <= x * 4 // w <= 12:
                    v = 8                   # one letter is red
            out[y][x] = v
    return out


if __name__ == '__main__':
    for s in shapes():
        if s[0].startswith(('cars', 'own')):
            save(s[0], paint_car(s, s[0].startswith('own')), 'sprites')
        elif s[0].startswith('signs'):
            save(s[0], [[v if v == CLEAR else v + 0x90 for v in r] for r in paint_sign(s)], 'sprites')
        else:
            # In a mirror: the car's front, small. Its paper is not drawn.
            p = pixels(0, s[1], s[2], s[3])
            save(s[0], [[(12 if y < s[3] * 0.45 else 6) if v else CLEAR for v in r] for y, r in enumerate(p)], 'sprites')
