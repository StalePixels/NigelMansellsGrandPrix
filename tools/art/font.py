#!/usr/bin/env python3
"""Paints the letters of the menus and those of the panel: a colour for each row, 0 to 7. The program adds the style."""
from colours import CLEAR
from paint import pixels, save

save('letters/menu', [[8 + y % 8 if v else 0 for v in r] for y, r in enumerate(pixels(1, 0xC39A, 1, 59 * 8))], 'front')
# The panel's glyphs keep their shape. The program makes tiles of them.
save('digits/panel', [[255 if v else 0 for v in r] for r in pixels(0, 0xF64C, 1, 36 * 8)], 'front')
