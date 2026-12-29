"""What the painting programs share: the original's pixels, and a PNG of a set."""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'map'))
sys.dont_write_bytecode = True
from PIL import Image  # noqa: E402
from colours import CLEAR, palette  # noqa: E402
from orig import ROOT, view  # noqa: E402


def pixels(bank, a, w, h):
    """h rows of 0 and 1, w bytes each."""
    m = view(bank)[0]
    return [[m[a + w * y + (x >> 3)] >> (7 - (x & 7)) & 1 for x in range(8 * w)] for y in range(h)]


def save(ident, rows, name):
    im = Image.new('P', (len(rows[0]), len(rows)))
    im.putpalette(palette(name))
    im.putdata([v for r in rows for v in r])
    path = os.path.join(ROOT, 'art', ident + '.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im.save(path)
