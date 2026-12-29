#!/usr/bin/env python3
"""Compares the rules in src/rules with the original's code, pass by pass, over whole races.

    rules.py [NAME ...]
"""
import concurrent.futures
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
sys.dont_write_bytecode = True
from orig import MEM  # noqa: E402

# Name, mode, circuit, distance, grid, seed, passes, style of the driver (host.c).
RUNS = [('free', 0, 0, 5, 0, 1, 6000, 0), ('practice', 15, 3, 10, 0, 2, 6000, 1), ('qualify', 128, 6, 5, 0, 3, 9000, 0),
        ('qualify2', 128, 4, 5, 0, 4, 9000, 3), ('race5', 255, 0, 5, 1, 5, 12000, 0), ('race10', 255, 6, 10, 4, 6, 12000, 2),
        ('race', 255, 9, 5, 7, 7, 12000, 2), ('pole', 255, 15, 5, 0, 8, 12000, 3), ('last', 255, 2, 20, 8, 9, 12000, 2),
        ('false', 255, 1, 5, 2, 10, 3000, 1), ('long', 255, 5, 255, 3, 11, 30000, 2)]
RUNS += [('any%d' % n, (0, 128, 255, 255)[n & 3], n % 16, (5, 10, 20, 255)[n // 4 & 3], n % 9, 20 + n, 5000, n % 4) for n in range(32)]
RUNS += [('end%d' % n, 255, 3 * n % 16, (2, 3, 5)[n % 3], n, 60 + n, 9000, 10 + (0, 2, 3, 2)[n % 4]) for n in range(8)]


def run(r):
    p = subprocess.run([OUT + '/host', OUT + '/banks.bin'] + [str(v) for v in r[1:]], capture_output=True, text=True, timeout=100)
    return r[0], p.returncode, p.stdout


if __name__ == '__main__':
    OUT = os.path.join(ROOT, 'build', 'test', 'rules')
    os.makedirs(OUT, exist_ok=True)
    open(OUT + '/banks.bin', 'wb').write(b''.join(bytes(MEM[b]) for b in range(8)))
    subprocess.run(['cc', '-DHOST', '-Wall', '-O2', '-I' + ROOT + '/src', '-o', OUT + '/host', HERE + '/host.c', HERE + '/../z80.c']
                   + [ROOT + '/src/rules/%s.c' % n for n in ('rules', 'player', 'others', 'fuel', 'radio', 'state')], check=True)
    runs = [r for r in RUNS if not sys.argv[1:] or r[0] in sys.argv[1:]]
    bad = 0
    with concurrent.futures.ThreadPoolExecutor(max(2, (os.cpu_count() or 4) - 2)) as pool:
        for name, code, text in pool.map(run, runs):
            bad |= code
            print(name + ':', text.strip()[:3000])
    sys.exit(bad != 0)
