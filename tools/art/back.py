#!/usr/bin/env python3
"""Paints the six horizons. Each is 512 x 16, and its PNG has the left and the right half of each row one under the other."""
from paint import pixels, save
from shapes import BACKS

FAR, CLOUD, NEAR, TREE, WALL, GLASS, PALM, TOWER = 32, 36, 38, 42, 47, 53, 58, 61
W, H = 512, 16


def ridge(p, x):
    """The highest row of the ground in a column: the clouds are not part of it."""
    y = H - 1
    top = H
    gap = 0
    while y >= 0:
        if p[y][x % W] or p[y][(x + 1) % W] or p[y][(x - 1) % W]:
            if p[y][x % W]:
                top = y
            gap = 0
        else:
            gap += 1
            if gap > 1:
                break
        y -= 1
    return top


def paint(name, p):
    out = [[24 + y // 2] * W for y in range(H)]
    hills = name in ('mountains', 'peaks', 'hills')
    tops = [ridge(p, x) for x in range(W)]
    tops = [min(tops[x], tops[(x + 1) % W] + 1, tops[x - 1] + 1) for x in range(W)]
    for y in range(H):
        for x in range(W):
            bit = p[y][x]
            solid = bit and (p[y][(x + 1) % W] or p[y][x - 1])
            if hills:
                if y >= tops[x]:
                    slope = tops[(x + 2) % W] - tops[x - 2]
                    lit = slope < 0 or (slope == 0 and x // 5 % 2)
                    deep = y - tops[x]
                    if name == 'hills':
                        v = TREE + (4 if deep == 0 and lit else 3 if lit else 2 if deep < 3 else 1)
                    else:
                        v = (FAR if name == 'mountains' else NEAR) + (3 if lit and deep < 3 else 2 if lit else 1 if deep < 5 else 0)
                        if tops[x] < 6 and deep < 2 + (x % 3 == 0) and y < 7:
                            v = CLOUD if lit else CLOUD + 1
                    out[y][x] = v
                elif solid or bit:
                    under = y + 1 < H and p[y + 1][x]
                    out[y][x] = CLOUD if under else CLOUD + 1
            elif name == 'trees':
                around = sum(p[y][(x + d) % W] for d in (-1, 0, 1)) + (y > 0 and p[y - 1][x]) + (y + 1 < H and p[y + 1][x])
                if y >= 12:
                    trunk = bit and p[y - 1][x] and y + 1 < H
                    out[y][x] = GLASS + 3 if trunk else TREE + (1 if bit else 0)
                elif bit or around >= 2:
                    v = TREE + (3 if (y == 0 or not p[y - 1][(x + 1) % W]) and bit else 2 if bit else 1)
                    if x > 0 and not p[y][x - 1] and not p[y][x - 2] and bit:
                        v = TREE + 4
                    out[y][x] = v
            else:
                wall = solid
                block = sum(p[y][(x + d) % W] for d in range(-5, 6)) + sum(p[y - 1][(x + d) % W] for d in range(-5, 6) if y)
                if y >= 12 and not wall and bit:
                    out[y][x] = TREE + 2
                elif wall or bit:
                    if name == 'city':
                        v = (TOWER if (x // 37) % 3 == 0 else WALL + 1) + min(2, (y < 6) + (x % 37 < 18))
                    elif palm(p, x, y):
                        v = GLASS + 3 if y >= 7 else PALM + (2 if y < 4 else 1)
                    else:
                        v = WALL + (5 if y and not p[y - 1][x] else 4 if y < 8 else 3)
                    out[y][x] = v
                elif block >= 9 and y > 1:
                    left = any(p[y][(x - d) % W] for d in range(1, 4))
                    right = any(p[y][(x + d) % W] for d in range(1, 4))
                    if left and right:
                        lamp = (x * 7 + y * 13) % 11 == 0
                        out[y][x] = GLASS + 2 if lamp else GLASS + (1 if y < 7 else 0)
                    elif y >= 13:
                        out[y][x] = TREE + 1
                elif y >= 14:
                    out[y][x] = TREE + (1 if (x + y) % 3 else 2)
    return out


# The palms of the original stand at these places, in each half.
PALMS = [(40, 53), (85, 111), (117, 133), (170, 183)]


def palm(p, x, y):
    return any(a <= x % 256 < b for a, b in PALMS)


for k, name in enumerate(BACKS):
    rows = paint(name, pixels(4, 0xC000 + 0x800 * k, 64, H))
    save('back/' + name, [r[a:a + 256] for r in rows for a in (0, 256)], 'race')
