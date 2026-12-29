#!/usr/bin/env python3
"""sheet.py OUT.png GROUP [SCALE [COLUMNS [PALETTE GROUP]]]: the painted pictures of a group on one sheet, on the colour of the road."""
import glob
import os
import sys

from PIL import Image

from colours import CLEAR, palette
from paint import ROOT

files = sorted(glob.glob(os.path.join(ROOT, 'art', sys.argv[2], '*.png')))
scale, cols = int((sys.argv[3:] or [4])[0]), int((sys.argv[4:] or [9])[0])
group = int((sys.argv[5:] or [0])[0])
ims = []
for f in files:
    q = Image.open(f)
    pal = palette('sprites') if sys.argv[2] in ('cars', 'own') else q.getpalette()
    im = Image.new('RGB', q.size, (110, 110, 110))
    base = 128 if sys.argv[2] == 'own' else 16 * group
    im.putdata([(110, 110, 110) if v == CLEAR else tuple(pal[3 * (v + base if sys.argv[2] in ('cars', 'own') else v):][:3]) for v in q.getdata()])
    ims.append(im)
w, h = max(i.width for i in ims) + 2, max(i.height for i in ims) + 2
out = Image.new('RGB', (w * cols, h * ((len(ims) + cols - 1) // cols)), (60, 110, 60))
for n, i in enumerate(ims):
    out.paste(i, (n % cols * w, n // cols * h))
out.resize((out.width * scale, out.height * scale), 0).save(sys.argv[1])
