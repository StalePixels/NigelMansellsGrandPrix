"""The palettes of the pictures. A colour is three digits, red green blue, 0 to 7."""
CLEAR = 227

# Layer 2 in a race. 1 to 31 and the lamps change as the program runs: src/view/colours.c.
RACE = {0: '000', 1: '361', 2: '250', 3: '700', 4: '777', 5: '777', 6: '444', 7: '333', 8: '776', 9: '555', 10: '333', 11: '222'}
for _n, _c in enumerate(['014', '014', '015', '025', '025', '026', '036', '036', '047', '047', '147', '157', '257', '357', '467', '567']):
    RACE[16 + _n] = _c                      # the sky, two rows each

# The horizons, from 32.
RACE.update({32 + n: c for n, c in enumerate([
    '124', '235', '346', '457', '777', '667',           # far mountains, snow and cloud
    '122', '233', '344', '455',                         # near rock
    '010', '020', '130', '241', '351',                  # trees and hills
    '221', '332', '443', '554', '665', '776',           # walls
    '135', '356', '750', '420', '531',                  # windows, light, trunks
    '020', '030', '241', '113', '224', '335'])})        # palms, towers

# The dashboard, from 64.
DASH = ['000', '111', '222', '333', '444', '555', '666', '777',         # 64 grey
        '112', '123', '234', '345', '456', '567', '677', '001',         # 72 steel
        '200', '300', '400', '500', '600', '700', '722', '744',         # 80 red
        '010', '020', '030', '141', '262', '474', '012', '023',         # 88 green, dark blue
        '310', '420', '530', '640', '750', '760', '772', '775',         # 96 amber
        '002', '013', '024', '046', '157', '377', '221', '332']         # 104 blue, brown
RACE.update({64 + n: c for n, c in enumerate(DASH)})
LAMP, GEAR = 160, 164                       # hot 1, hot 2, over, ignition, then neutral and six gears
for _n in range(16):
    RACE[LAMP + _n] = '300'
BAR = 176                                   # the bars: green, amber, red
RACE.update({176: '272', 177: '760', 178: '710', 179: '040', 180: '430', 181: '300', 182: '777', 183: '754'})


def rgb(c):
    return tuple(int(d) * 255 // 7 for d in c)


def group(*colours):
    """16 colours of a sprite group. Number 3 is the clear one."""
    c = list(colours)
    c.insert(3, '707')
    return c + ['000'] * (16 - len(c))


def car(*body):
    """black, dark, tyre, light tyre, grey, silver, white, five of the body, two of red lamp, one of glow."""
    return group('000', '111', '222', '333', '444', '666', '777', *body, '400', '710', '750')


SPRITES = [
    car('200', '400', '600', '711', '744'),      # red
    car('002', '004', '016', '137', '467'),      # blue
    car('210', '430', '640', '760', '775'),      # yellow
    car('010', '020', '131', '262', '575'),      # green
    car('222', '334', '556', '667', '777'),      # white
    car('201', '403', '505', '616', '747'),      # purple
    car('012', '124', '036', '057', '377'),      # light blue
    car('310', '520', '730', '741', '764'),      # orange
    car('012', '024', '640', '760', '776'),      # the player: yellow, white and blue
    group('000', '111', '222', '333', '555', '777', '400', '600', '730', '750', '013', '025', '137', '030', '151'),     # signs
    group('000', '700', '400', '744', '070', '030', '474', '222', '111', '333', '750'),                         # lights
]
while len(SPRITES) < 16:
    SPRITES.append(['000'] * 16)

# Styles of letters, 8 rows each, from 8 * the style. The panel's numbers and the radio use them too.
STYLES = [
    ['000'] * 8,
    ['577', '577', '467', '357', '257', '247', '137', '026'],        # 1 cyan
    ['776', '775', '774', '763', '762', '751', '640', '530'],        # 2 yellow
    ['777', '777', '777', '667', '666', '556', '555', '445'],        # 3 white
    ['765', '754', '743', '731', '720', '710', '600', '500'],        # 4 red
    ['676', '575', '474', '373', '262', '151', '141', '030'],        # 5 green
    ['747', '737', '726', '615', '604', '503', '402', '301'],        # 6 magenta
]
FRONT = {8 * s + n: c for s, row in enumerate(STYLES) for n, c in enumerate(row)}
# The pages: a sky at dusk, a road, flags. From 64.
FRONT.update({64 + n: c for n, c in enumerate(
    ['001', '002', '012', '102', '103', '203', '204', '303', '403', '412', '513', '522', '622', '631', '731', '741',
     '000', '111', '222', '333', '444', '555', '666', '777', '200', '400', '600', '711', '010', '020', '030', '141',
     '002', '014', '026', '257', '210', '430', '640', '760', '775', '112', '223', '334', '445', '556', '667', '113'])})


def palette(name):
    """768 numbers for a PNG."""
    out = []
    for n in range(256):
        c = SPRITES[n >> 4][n & 15] if name == 'sprites' else {'race': RACE, 'front': FRONT}[name].get(n, '000')
        out += rgb('707' if n == CLEAR else c)
    return out
