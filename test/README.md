# Tests

Each one ends with 0 when all is equal, and prints what differs. They need the original in `original/`.

| Variable | What it is |
|---|---|
| `MANSELL_HARNESS` | the folder of pinesy-harness, for the tests that run the game on the Next |
| `PINESY_HARNESS_IMAGES` | a folder for the SD card images of those runs, outside the project |
| `MANSELL_BUILD` | `release`, or `debug` |

| Test | What it compares |
|---|---|
| `rules/rules.py [NAME ...]` | the rules with the original's code, which runs in a small Z80 (`z80.c`), for each pass of whole races. It needs a C compiler and no emulator |
| `rules/next.py` | the rules as they are compiled for the Next with the same source on this computer, for each call in a race that the Next drives |

`next/look.sh NAME SECONDS PROBE` is one run on the Next with a Lua probe. `next/flow.lua` presses keys, writes state and takes pictures at given frames. `next/costs.lua` measures the parts of a picture in lines of the display and counts the pictures, and `next/worst.lua` does it for the busiest scene, with all eight cars near. `next/champ.sh` plays a championship to its tables, and saves and restores it.

After a change, run the tests of what changed.
