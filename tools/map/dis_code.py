"""Where the code of the original is, from the tracer in dis.py."""
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ENTRIES = {0: ['76a4', '981e', '90e1'], 1: ['c000']}


def code_ranges(bank):
    """[(address, length)]: each run of code."""
    from orig import OUT
    os.makedirs(OUT, exist_ok=True)
    subprocess.run([sys.executable, '-B', os.path.join(HERE, 'dis.py'), str(bank)] + ENTRIES[bank], check=True, stdout=subprocess.DEVNULL)
    out = []
    for line in open(os.path.join(OUT, 'code%d.lst' % bank)):
        m = re.match(r'  ([0-9a-f]{4})  ([0-9a-f]+) ', line)
        if m:
            a, n = int(m[1], 16), len(m[2]) // 2
            if out and sum(out[-1]) == a:
                out[-1][1] += n
            else:
                out.append([a, n])
    return [tuple(r) for r in out if bank == 1 or r[0] < 0xC000]
