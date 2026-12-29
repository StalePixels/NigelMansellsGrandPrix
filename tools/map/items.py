#!/usr/bin/env python3
"""Writes tools/map/map.json and gfx/pictures.json from the original.

The first says where every thing is, the second is what the program loads.
"""
import json
import os
import re

from dis_code import code_ranges
from orig import ROOT, SRC, place, view
from shapes import (BACKS, CARS, CAR_LINES, LINES, MIRROR, OWN, OWN_LINES, SIGNS, SIGN_LINES, SPIN, SPIN_LINES, line_end, outlines,
                    shapes, word)


def pieces(places):
    """Runs of places in the file: [{'file', 'offset', 'length'}]."""
    out = []
    for p in places:
        assert p >= 0
        if out and out[-1]['offset'] + out[-1]['length'] == p:
            out[-1]['length'] += 1
        else:
            out.append({'file': 1, 'offset': p, 'length': 1})
    return out


def item(ident, kind, bank, address, length, **more):
    return dict({'id': ident, 'kind': kind, 'bank': bank, 'address': '0x%04X' % address,
                 'pieces': pieces(view(bank)[1][address:address + length])}, **more)


# Tables of the program: name, address, length, who reads it.
TABLES = [
    ('course/bytes', 0x784B, 0x261, '0x7C53'), ('course/pointers', 0x7AAC, 32, '0x7C22'), ('course/laps', 0x7ACC, 16, '0x7BF7'),
    ('course/horizons', 0x7ADC, 32, '0x7C31'), ('course/colours', 0x7AFC, 48, '0x7C0F'), ('course/lengths', 0x7B2C, 64, '0x7C3E'),
    ('course/qualify_max', 0x7B6D, 16, '0x7BE0'), ('course/qualify_step', 0x7B7D, 16, '0x7BE8'), ('course/tanks', 0x7B8D, 16, '0x7BBD'),
    ('car/tops', 0x7CF9, 8, '0x7CDF'), ('grid/lines', 0x7DC9, 10, '0x7C88'), ('grid/cars', 0x7DD3, 72, '0x7C96'),
    ('view/steps', 0x83D4, 34, '0x82AD'), ('view/edges', 0x83F6, 74, '0x84F9'), ('view/far', 0x8440, 80, '0x84D8'),
    ('view/lane', 0x8490, 65, '0x8554'), ('steer/by', 0x881A, 8, '0x8791'), ('sign/places', 0x8DE1, 60, '0x8CFF'),
    ('start/lamp', 0x8E1D, 8, '0x8E2B'), ('text/countdown', 0x8EF1, 12, '0x8EC9'), ('bend/force', 0x92A6, 16, '0x911C'),
    ('own/spin_places', 0x9453, 8, '0x93DC'), ('own/pictures', OWN, 28, '0x92BD'), ('own/spin_pictures', SPIN, 32, '0x93BC'),
    ('cars/pictures', 0x9497, 252, '0x95DA'), ('cars/views', CARS, 14, '0x95DA'), ('view/sizes', 0x976A, 32, '0x9748'),
    ('view/heights', 0x978A, 9, '0x974D'), ('cars/places', 0x9793, 63, '0x95B0'), ('cars/outlines', CAR_LINES, 126, '0x95C7'),
    ('mirror/road', 0xA949, 28, '0xA8DF'), ('mirror/pictures', MIRROR, 36, '0xAAF4'), ('mirror/sizes', 0xAA5E, 23, '0xAAE3'),
    ('panel/needle', 0xAE18, 120, '0xADDB'), ('sound/notes', 0xB01B, 60, '0xB001'), ('text/names', 0xB2FE, 16, '0xB2F2'),
    ('text/stops', 0xB453, 16, '0xB445'), ('text/grid', 0xB4F2, 18, '0xB4DF'), ('text/positions', 0xB539, 18, '0xB52B'),
    ('text/laps', 0xB54B, 8, '0xB37C'), ('own/outlines', OWN_LINES, 14, '0x92F4'), ('own/spin_outlines', SPIN_LINES, 16, '0x93F3'),
    ('sign/outlines', SIGN_LINES, 36, '0x8D41'), ('sign/kinds', SIGNS, 10, '0x8D61'), ('sign/pictures', SIGNS + 10, 180, '0x8D6E'),
]


def items():
    out = [item('table/' + n.replace('/', '_'), 'table', 0, a, k, used_by=u) for n, a, k, u in TABLES]
    out.append({'id': 'loading/screen', 'kind': 'screen', 'bank': 5, 'address': '0x4000', 'pieces': pieces(place(0x1200 + n) for n in range(6912))})
    for name, a, w, h, lines, above in shapes():
        out.append(item(name, 'bitmap', 0, a, w * h, width_bytes=w, height=h))
    for a, n in outlines():
        out.append(item('outline/%04x' % a, 'outline', 0, a, n, used_by='0x97D2 and 0x8D8A'))
    out.append(item('road/lines', 'table', 0, LINES, 0x600, used_by='0x8282'))
    # The rows of the road, one after the other, each to the end that the longest reader needs.
    first, last = line_end()
    out.append(item('road/rows', 'runs', 0, first, last - first, used_by='0x830A'))
    out.append(item('font/panel', 'font', 0, 0xF64C, 288, used_by='0x7F50 and 0x7F3B'))
    for k, name in enumerate(BACKS):
        for half in range(2):
            out.append(item('back/%s%s' % (name, '_4' if half else ''), 'plain', 4, 0xC000 + 0x800 * k + 0x400 * half, 1024, width_bytes=64,
                            height=16, used_by='0x905D'))
    out.append(item('panel/picture', 'plain', 3, 0xC000, 111 * 32, width_bytes=32, height=111, used_by='0x7E85'))
    out.append(item('panel/colours', 'attributes', 3, 0xC000 + 111 * 32, 416, used_by='0x7EAE'))
    out.append(item('text/radio', 'text', 6, 0xC000, 0x4E8, used_by='0xB775'))
    out.append(item('font/menu', 'font', 1, 0xC39A, 59 * 8, used_by='0xC233'))
    for name, a, n, used in [('text/keys', 0xC1D2, 64, '0xC1C0'), ('text/menu', 0xC292, 264, '0xC02D'), ('text/pages', 0xC5B4, 0x9F2, '0xD178'),
                             ('text/circuits', 0xCFA6, 32, '0xD248'), ('text/championship', 0xCFC6, 0x1A2, '0xD2DB'),
                             ('text/results', 0xD427, 79, '0xD662'), ('text/drivers', 0xD581, 18, '0xD51D'), ('text/table', 0xD593, 50, '0xD691'),
                             ('text/points', 0xD5C5, 9, '0xD682'), ('text/save', 0xD6D3, 292, '0xD802'), ('text/restore', 0xD8CF, 174, '0xD988')]:
        out.append(item(name, 'table' if name in ('text/keys', 'text/circuits', 'text/drivers', 'text/points') else 'text', 1, a, n, used_by=used))
    out += [item('program/%04x' % a, 'code', 0, a, n) for a, n in code_ranges(0)]
    out += [item('menus/%04x' % a, 'code', 1, a, n) for a, n in code_ranges(1)]
    # What the program changes as it runs, where no table or code is.
    m, src = view(0)
    used = {n for it in out for p in it['pieces'] for n in range(p['offset'], p['offset'] + p['length'])}
    a = 0x76A4
    while a < 0xB95C:
        n = a
        while n < 0xB95C and src[n] not in used:
            n += 1
        if n > a:
            out.append(item('state/%04x' % a, 'state', 0, a, n - a))
        a = max(n, a + 1)
    for t in range(40):
        out.append({'id': 'disk/track%d' % t, 'kind': 'header', 'pieces': [{'file': 1, 'offset': 4864 * t + (256 if not t else 0), 'length': 256}]})
    out.append({'id': 'disk/header', 'kind': 'header', 'pieces': [{'file': 1, 'offset': 0, 'length': 256}]})
    out.append({'id': 'disk/loader', 'kind': 'code', 'pieces': [{'file': 1, 'offset': 512, 'length': 4096 + 128}] + pieces(place(n) for n in range(0x1200))})
    out.append({'id': 'disk/saved', 'kind': 'state', 'pieces': pieces(place(38 * 4608 + 4 * 512 + n) for n in range(512)), 'used_by': '0xDA4A of bank 1'})
    return out


def pictures():
    """gfx/pictures.json: the regions, and the pictures that the program shows."""
    def data(a, n):
        return [place(a + k) for k in range(n)]
    # Memory from 0x4000 on, so that a page here is a page there. The 8 bytes at 0x5B00 are not the original's.
    main = data(0x1200, 0x1B00) + data(0x1200, 8) + [SRC[5 if a < 0x8000 else 2][a & 0x3FFF] for a in range(0x5B08, 0xBFF0)]
    regions = [('main', 48, 0x4000, main), ('texts', 52, 0xC000, data(0x11200, 0x1B50)), ('radio', 53, 0xC000, data(0x10C00, 0x4E8)),
               ('panel', 54, 0xC000, data(0xCC00, 0xF80)), ('font', 55, 0xF64C, data(0x7800 + 0x364C, 0x165)), ('back', 56, 0xC000, data(0xDC00, 0x3000))]
    out = []
    for name, a, w, h, *_ in shapes():
        out.append({'id': name, 'region': 'main' if a < 0xC000 else 'font', 'address': '0x%04X' % a, 'kind': 'bitmap', 'width_bytes': w, 'height': h, 'sets': ['sprites']})
    out.append({'id': 'dash/picture', 'region': 'panel', 'address': '0xC000', 'kind': 'bitmap', 'width_bytes': 32, 'height': 111, 'sets': ['race']})
    for k, name in enumerate(BACKS):
        # 512 pixels in a row: two columns of 32 bytes would not be a picture of the table, so it is 32 rows of 256.
        out.append({'id': 'back/' + name, 'region': 'back', 'address': '0x%04X' % (0xC000 + 0x800 * k), 'kind': 'bitmap', 'width_bytes': 32,
                    'height': 32, 'sets': ['race']})
    out.append({'id': 'digits/panel', 'region': 'font', 'address': '0xF64C', 'kind': 'font', 'width_bytes': 1, 'height': 8, 'count': 36, 'sets': ['front']})
    out.append({'id': 'letters/menu', 'region': 'texts', 'address': '0xC39A', 'kind': 'font', 'width_bytes': 1, 'height': 8, 'count': 59,
                'sets': ['front']})
    groups = [{'name': 'main', 'region': 'main', 'page': 58, 'pages': 10, 'pictures': ['cars', 'own', 'signs']},
              {'name': 'texts', 'region': 'texts', 'page': 68, 'pages': 1, 'pictures': ['letters']},
              {'name': 'radio', 'region': 'radio', 'page': 69, 'pages': 0, 'pictures': []},
              {'name': 'font', 'region': 'font', 'page': 69, 'pages': 1, 'pictures': ['digits', 'mirror']},
              {'name': 'panel', 'region': 'panel', 'page': 70, 'pages': 4, 'pictures': ['dash']},
              {'name': 'back', 'region': 'back', 'page': 74, 'pages': 6, 'pictures': ['back']}]
    return {'regions': [{'name': n, 'page': p, 'first': '0x%04X' % a, 'pieces': pieces(d)} for n, p, a, d in regions], 'groups': groups,
            'sets': [{'name': 'sprites', 'first': 0, 'count': 256}, {'name': 'race', 'first': 0, 'count': 256},
                     {'name': 'front', 'first': 0, 'count': 256}],
            'pictures': out, 'data': []}


def write(path, data):
    text = json.dumps(data, indent=1)
    text = re.sub(r'\{\s*("(?:file|name|id)"[^{}\[\]]*(?:\[[^{}\[\]]*\][^{}\[\]]*)?)\}', lambda m: '{' + re.sub(r'\s+', ' ', m[1]).strip() + '}', text)
    with open(os.path.join(ROOT, path), 'w') as f:
        f.write(text + '\n')


if __name__ == '__main__':
    write('tools/map/map.json', items())
    write('gfx/pictures.json', pictures())
