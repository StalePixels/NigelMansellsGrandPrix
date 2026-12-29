#!/usr/bin/env python3
"""Compares the rules as they are compiled for the Next with the same source on this computer. The Next drives a race and logs
its state before each call. Here every call is made again from that state, and the result must be the next state of the log."""
import ctypes
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
OUT = os.path.join(ROOT, 'build', 'test', 'rules')
sys.path[:0] = [os.path.join(ROOT, 'tools', 'map'), os.path.join(HERE, '..', 'next')]
sys.dont_write_bytecode = True
from offsets import SIZE, structs  # noqa: E402
from orig import MEM  # noqa: E402

S = structs()
RACE = S['race_t']
FULL = SIZE['race_t']
SHIFTS = [RACE['bend'] + n * SIZE['bend_t'] + S['bend_t']['shift'] for n in (0, 1)]
RECORD = 4 + FULL + 168 + 60 + 14
SOURCE = '''
#include <string.h>
#include "rules/rules.h"
unsigned char memory[65536], bank6[16384];
unsigned short noise;
unsigned char rnd(void) { noise ^= noise << 7; noise ^= noise >> 9; noise ^= noise << 8; return noise & 0x7F; }
void ay_out(unsigned char r, unsigned char v) { }
void orig_take(unsigned short a, void *to, unsigned short n) { memcpy(to, memory + a, n); }
unsigned char radio_byte(unsigned short a) { return bank6[a & 0x3FFF]; }
unsigned size_of(void) { return sizeof(race_t); }
'''


def build():
    os.makedirs(OUT, exist_ok=True)
    open(OUT + '/glue.c', 'w').write(SOURCE)
    subprocess.run(['cc', '-shared', '-fpack-struct=1', '-DHOST', '-O1', '-I' + ROOT + '/src', '-o', OUT + '/rules.so', OUT + '/glue.c']
                   + [ROOT + '/src/rules/%s.c' % n for n in ('rules', 'player', 'others', 'fuel', 'radio', 'state')], check=True)
    lib = ctypes.CDLL(OUT + '/rules.so')
    (ctypes.c_ubyte * 65536).in_dll(lib, 'memory')[:] = bytes(16384) + bytes(MEM[5]) + bytes(MEM[2]) + bytes(MEM[0])
    (ctypes.c_ubyte * 16384).in_dll(lib, 'bank6')[:] = bytes(MEM[6])
    assert lib.size_of() == FULL + 12, 'race_t is not packed as on the Next'
    return lib


def check(log):
    lib = build()
    race = (ctypes.c_ubyte * (FULL + 12)).in_dll(lib, 'race')
    cars = (ctypes.c_ubyte * 168).in_dll(lib, 'cars')
    edge = (ctypes.c_ubyte * 60).in_dll(lib, 'edge')
    mirror = (ctypes.c_ubyte * 14).in_dll(lib, 'mirror_edge')
    noise = ctypes.c_ushort.in_dll(lib, 'noise')
    place = []                                  # of each byte of the Next's race_t here, or None for a pointer
    at = 0
    for n in range(FULL):
        pointer = [p for p in SHIFTS if p <= n < p + 2]
        if pointer:
            place.append(None)
            at += 8 if n == pointer[0] else 0
        else:
            place.append(at)
            at += 1
    names = {}
    for f, o in RACE.items():
        names[o] = f
    data = open(log, 'rb').read()
    # The caller writes these between two calls.
    free = {RACE[f] + k for f, n in (('input', 1), ('digits', 1), ('lap_new', 1), ('mode', 1), ('circuit', 1), ('distance', 1),
                                     ('false_starts', 1), ('hold', 1)) for k in range(n)}
    free |= {RACE[f] for f in os.environ.get('MANSELL_POKED', '').split() if f in RACE}
    count, bad, ready = {'S': 0, 'F': 0, 'P': 0}, 0, False
    for i in range(0, len(data) - 2 * RECORD + 1, RECORD):
        a, b = data[i:i + RECORD], data[i + RECORD:i + 2 * RECORD]
        kind = chr(a[0])
        ready = ready or kind == 'S'
        if not ready:
            continue
        state = a[4:4 + FULL]
        for n, p in enumerate(place):
            if p is not None:
                race[p] = state[n]
        cars[:] = a[4 + FULL:4 + FULL + 168]
        edge[:] = a[172 + FULL:232 + FULL]
        mirror[:] = a[232 + FULL:246 + FULL]
        noise.value = a[2] | a[3] << 8
        if kind == 'S':
            lib.race_setup()
        elif kind == 'F':
            lib.race_frame()
        else:
            lib.race_part(a[1])
        count[kind] += 1
        want = b[4:]
        have = bytes(race[p] if p is not None else want[n] for n, p in enumerate(place)) + bytes(cars) + bytes(edge) + bytes(mirror)
        diff = [n for n in range(len(want)) if want[n] != have[n] and n not in free]
        if diff:
            bad += 1
            if bad < 12:
                n = diff[0]
                what = names.get(max(o for o in names if o <= n)) if n < FULL else 'car %d + %d' % divmod(n - FULL, 21) if n < FULL + 168 else 'edge'
                print('call %d %s%d: %s is %d on the Next, %d here (%d bytes differ)' % (i // RECORD, kind, a[1], what, want[n], have[n], len(diff)))
    print('%s: %d setups, %d frames, %d parts, laps %d' % ('DIFFERENT' if bad else 'equal', count['S'], count['F'], count['P'],
                                                          data[-RECORD + 4 + RACE['laps']]))
    return bad or not count['P']


if __name__ == '__main__':
    log = os.path.join(OUT, 'next.log')
    o = {k: RACE[k] for k in ('mode', 'side', 'lights', 'dead', 'gear', 'revs', 'bends', 'speed', 'lane', 'steer', 'input')}
    o.update(wait=RACE['gear_wait'], size=FULL)
    env = dict(os.environ, MANSELL_LOG=log, MANSELL_DRIVE='1', MANSELL_OFFSETS=' '.join('%s=%d' % v for v in o.items()),
               MANSELL_KEYS='260,2,6;300,D,6;330,ENTER,6;390,2,6',
               MANSELL_POKES=';'.join('%d,race,%d,%d' % (f, RACE[n], v) for f, n, v in
                                      ((470, 'laps', 3), (470, 'best', 82), (470, 'dead', 255), (900, 'seconds2', 29))),
               MANSELL_SHOTS=os.environ.get('MANSELL_SHOTS', '1100 1300 1500 1700 1900 2100 2300 2500 2700 2900'))
    os.environ['MANSELL_POKED'] = 'laps best dead seconds2'
    subprocess.run([os.path.join(HERE, '..', 'next', 'look.sh'), 'rules', '80', HERE + '/next.lua'], env=env, check=True)
    sys.exit(bool(check(log)))
