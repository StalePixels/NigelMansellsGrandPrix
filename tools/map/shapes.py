"""The pictures of the original that the race code finds through its tables.

Each is (id, address, width in bytes, height, address of its outline or None, rows of the
outline above the picture). An outline has two bytes for each row, the first and the last
pixel: the code clears what is between them, then puts the set bits over it.
"""
from orig import view

M = view(0)[0]
VIEWS = 7
SIZES = 9
CARS, CAR_LINES = 0x9593, 0xA28F            # a pointer for each view, then 4 bytes for each size
OWN, OWN_LINES = 0x945B, 0xB95C             # the player's car, 7 steering positions
SPIN, SPIN_LINES = 0x9477, 0xBBD2           # the player's car as it spins, 8
SIGNS, SIGN_LINES = 0xBED2, 0xBBE2          # beside the road, 5 kinds, of 2 forms
MIRROR = 0xAA3A                             # cars in the mirrors
LINES = 0xF04C                              # the rows of the road: 4 shifts of 2 pixels, 4 phases, 48 rows
BACKS = ['mountains', 'peaks', 'trees', 'city', 'palms', 'hills']


def word(a):
    return M[a] | M[a + 1] << 8


def entry(a):
    return word(a), M[a + 2], M[a + 3]


def shapes():
    out = []

    def add(name, at, lines, above):
        a, w, h = entry(at)
        out.append((name, a, w, h, word(lines) if lines else None, above and h >= 8))

    for v in range(VIEWS):
        for s in range(SIZES):
            add('cars/view%d_%d' % (v, s), word(CARS + 2 * v) + 4 * s, CAR_LINES + 2 * (9 * v + s), 1)
    for n in range(7):
        add('own/turn%d' % n, OWN + 4 * n, OWN_LINES + 2 * n, 1)
    for n in range(7):                      # the eighth is turn3
        add('own/spin%d' % n, SPIN + 4 * n, SPIN_LINES + 2 * n, 1)
    for k in range(5):
        for s in range(SIZES):
            add('signs/kind%d_%d' % (k, s), word(SIGNS + 2 * k) + 4 * s, SIGN_LINES + 2 * (9 * (k & 1) + s), 0)
    for n in range(SIZES):
        add('mirror/size%d' % n, MIRROR + 4 * n, None, 0)
    return out


def outline(shape):
    """For each row of a picture, the pixels that are the thing: a set."""
    name, a, w, h, lines, above = shape
    size = 4 if name.startswith('signs') else 2
    rows = []
    for r in range(h):
        at = lines + size * (r + above)
        row = set()
        for k in range(0, size, 2):
            row |= set(range(M[at + k], M[at + k + 1] + 1))
        rows.append(row)
    return rows


def outlines():
    """[(address, length)] of all the outlines, each once."""
    out = {}
    for name, a, w, h, lines, above in shapes():
        if lines:
            out[lines] = max(out.get(lines, 0), (4 if name.startswith('signs') else 2) * (h + above))
    return sorted(out.items())


def row(shift, phase, n):
    """The 32 bytes of a row of the road, and the address after them."""
    p = 0xC000 + word(LINES + 0x180 * shift + 0x60 * phase + 2 * n)
    out = b''
    while len(out) < 32:
        out += bytes([M[p + 1]]) * M[p]
        p += 2
    return out[:32], p


def line_end():
    ends = [row(s, p, n)[1] for s in range(4) for p in range(4) for n in range(48)]
    starts = [0xC000 + word(LINES + 2 * n) for n in range(4 * 4 * 48)]
    return min(starts), max(ends)


if __name__ == '__main__':
    for x in shapes():
        print('%-14s %04x %d x %d  outline %04x +%d' % (x[:4] + (x[4] or 0, x[5])))
