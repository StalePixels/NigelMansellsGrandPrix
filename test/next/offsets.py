"""Where a field of car_t, bend_t or race_t is on the Next, from src/rules/rules.h: offsets.py STRUCT [FIELD ...]"""
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
SIZE = {'uint8_t': 1, 'int8_t': 1, 'uint16_t': 2, 'int16_t': 2, '*': 2}
LENGTH = {'CARS': 8, 'ROWS': 60}


def structs():
    text = re.sub(r'/\*.*?\*/', '', open(os.path.join(HERE, '..', '..', 'src', 'rules', 'rules.h')).read(), flags=re.S)
    out = {}
    for body, name in re.findall(r'typedef struct \{(.*?)\} (\w+);', text, re.S):
        at, fields = 0, {}
        for kind, names in re.findall(r'(\w+)\s+([^;]+);', body):
            for n in names.split(','):
                m = re.match(r'\s*(\*?)(\w+)(?:\[(\w+)\])?', n)
                count = int(LENGTH.get(m[3], m[3])) if m[3] else 1
                fields[m[2]] = at
                at += (2 if m[1] else SIZE[kind]) * count
        SIZE[name] = at
        out[name] = fields
    return out


if __name__ == '__main__':
    s = structs()[sys.argv[1]]
    print(' '.join(str(s[f]) for f in sys.argv[2:]) if sys.argv[2:] else '%s %d\n%s' % (sys.argv[1], SIZE[sys.argv[1]], s))
