#!/bin/sh
# Paints every picture, then makes the palettes and the masks that git keeps.
set -e
cd "$(dirname "$0")/../.."
for p in loading dash back sprites font; do python3 -B tools/art/$p.py; done
tools/masks.py palette loading art/loading/screen.png
tools/masks.py palette race art/dash/picture.png
tools/masks.py palette sprites art/cars/view3_0.png
tools/masks.py palette front art/letters/menu.png
tools/masks.py make
tools/masks.py check
