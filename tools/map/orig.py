"""The original's memory as the running game has it, with the place in the file of every byte.

The disk has a Speedlock +3 loader that protects only itself. The data from track 1 on is
plain, in sectors of 512 bytes in order. PARTS says which run of that data is in which RAM
bank. MEM[bank] has 16384 bytes, and SRC[bank] has the offset in the DSK of each, or -1.
"""
import glob
import os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, 'build', 'map')
DSK = open(glob.glob(os.path.join(ROOT, 'original', '*.dsk'))[0], 'rb').read()

# Offset in the data of the disk, length, RAM bank, offset in the bank.
PARTS = [(0x1200, 0x1B00, 5, 0x0000), (0x2D00, 0x4A4C, 5, 0x35A4), (0x7800, 0x3800, 0, 0x0000),
         (0xB000, 0x1B9C, 5, 0x1B08), (0xCC00, 0x1000, 3, 0x0000), (0xDC00, 0x3000, 4, 0x0000),
         (0x10C00, 0x0600, 6, 0x0000), (0x11200, 0x3200, 1, 0x0000)]


def place(n):
    """The offset in the DSK of byte n of the data, which starts at track 1."""
    return 5120 + n // 4608 * 4864 + n % 4608


MEM = {b: bytearray(16384) for b in range(8)}
SRC = {b: [-1] * 16384 for b in range(8)}
for _at, _length, _bank, _to in PARTS:
    for _n in range(_length):
        _b, _a = _bank, _to + _n
        if _a >= 0x4000:                    # bank 5 is followed by bank 2
            _b, _a = 2, _a - 0x4000
        MEM[_b][_a], SRC[_b][_a] = DSK[place(_at + _n)], place(_at + _n)


def view(bank):
    """(64K of memory, places) with a RAM bank at 0xC000 and no ROM."""
    none = [-1] * 16384
    return (bytes(16384) + bytes(MEM[5]) + bytes(MEM[2]) + bytes(MEM[bank]),
            none + SRC[5] + SRC[2] + SRC[bank])
