"""Morse icon source: draws A-Z and writes, at 80px and at an exact 2x (160px):
  art/svg/<Name>_<size>px.svg     editable vectors
  resources/icons/<L>.pdc         80px, black and white Pebble 2 Duo (flint)
  resources/icons/<L>~color.pdc   160px, Pebble Time 2 (emery) and Round 2 (gabbro)

Rules enforced (Pebble iconography style guide):
  * every segment is 0, 3:1, 2:1, 1:1, 1:2, 1:3 or vertical
  * points sit on pixels or half pixels, inside the canvas
  * the dots/dashes match the letter's morse code
The morse marks are always the LAST commands of each icon, in signalling order, so
the app can recolour mark i via command (num_commands - num_marks + i).
"""
import os, struct, sys

HERE = os.path.dirname(os.path.abspath(__file__))
MORSE = dict(A='.-', B='-...', C='-.-.', D='-..', E='.', F='..-.', G='--.', H='....', I='..',
             J='.---', K='-.-', L='.-..', M='--', N='-.', O='---', P='.--.', Q='--.-', R='.-.',
             S='...', T='-', U='..-', V='...-', W='.--', X='-..-', Y='-.--', Z='--..')
BLACK, WHITE, MARK = '#000000', '#FFFFFF', '#FF5500'   # MARK = GColorOrange
ICONS = {}
W = 7  # thickness of every dot and dash


def shape(*pts, sw=4, fill=WHITE, stroke=BLACK, check=True):
    return dict(k='path', pts=pts, open=False, sw=sw, fill=fill, stroke=stroke, check=check)

def line(*pts, sw=4, stroke=BLACK):
    return dict(k='path', pts=pts, open=True, sw=sw, fill=None, stroke=stroke, check=True)

def dash(x1, y1, x2, y2):
    return dict(line((x1, y1), (x2, y2), sw=W, stroke=MARK), mark='-')

def dot(x, y, r=3):  # r is Pebble's radius: diameter is 2r+1 px
    return dict(k='circle', c=(x, y), r=r, mark='.')

def mir(s, axis=81):  # mirror a shape left/right (81 = centre line x=40.5)
    return dict(s, pts=tuple((axis - x, y) for x, y in s['pts']))

def shift(s, dx):
    if s['k'] == 'circle':
        return dict(s, c=(s['c'][0] + dx, s['c'][1]))
    return dict(s, pts=tuple((x + dx, y) for x, y in s['pts']))

def icon(name, *cmds):
    ICONS[name[0]] = (name, list(cmds))


icon('Archery',
     line((28, 8), (16, 32)), line((16, 49), (28, 73)),
     shape((28, 4), (36, 4), (54, 22), (60, 34), (60, 47), (54, 59), (36, 77), (28, 77),
           (28, 71), (32, 71), (46, 57), (50, 49), (50, 32), (46, 24), (32, 10), (28, 10)),
     line((62, 41), (66, 41)),
     shape((66, 30), (77, 41), (66, 52)),
     dot(12.5, 40.5), dash(23.5, 40.5, 42.5, 40.5))

icon('Banjo',
     line((63, 7), (58, 2)), line((73, 17), (78, 22)),
     shape((14, 34), (34, 34), (46, 46), (46, 66), (34, 78), (14, 78), (2, 66), (2, 46)),
     shape((26, 42), (58, 10), (70, 22), (38, 54)),
     shape((58, 10), (66, 2), (78, 14), (70, 22)),
     dash(14.5, 65.5, 26.5, 53.5), dot(38.5, 41.5), dot(47.5, 32.5), dot(56.5, 23.5))

_candy = shape((19, 13), (30, 13), (38, 21), (38, 32), (30, 40), (19, 40), (11, 32), (11, 21))
_swirl = line((17, 27), (17, 23), (21, 19), (28, 19), (32, 23), (32, 30), (28, 34), (22, 34), sw=2)
icon('Candy', _candy, _swirl, shift(_candy, 40), shift(_swirl, 40),
     dash(9.5, 63.5, 17.5, 47.5), dot(24.5, 26.5), dash(49.5, 63.5, 57.5, 47.5), dot(64.5, 26.5))

icon('Dog',
     line((8, 38), (2, 32), (2, 20)),
     shape((8, 38), (56, 38), (56, 73), (46, 73), (46, 59), (18, 59), (18, 73), (8, 73)),
     shape((40, 8), (36, 8), (30, 14), (30, 28), (34, 32), (40, 26)),
     shape((68, 8), (72, 8), (78, 14), (78, 28), (74, 32), (68, 26)),
     shape((40, 8), (68, 8), (68, 28), (62, 40), (46, 40), (40, 28)),
     shape((51, 30), (57, 30), (54, 33), sw=2, fill=BLACK),
     dash(16.5, 48.5, 38.5, 48.5), dot(48.5, 19.5), dot(59.5, 19.5))

icon('Eye',
     shape((3, 39), (11, 31), (33, 20), (48, 20), (70, 31), (78, 39),
           (78, 42), (70, 50), (48, 61), (33, 61), (11, 50), (3, 42)),
     shape((35, 27), (46, 27), (54, 35), (54, 46), (46, 54), (35, 54), (27, 46), (27, 35)),
     dot(40.5, 40.5, 5))

icon('Firetruck',
     shape((10, 34), (38, 6), (46, 14), (18, 42)),
     line((18, 26), (26, 34), sw=3), line((24, 20), (32, 28), sw=3), line((30, 14), (38, 22), sw=3),
     shape((4, 40), (50, 40), (50, 30), (66, 30), (76, 40), (76, 62), (4, 62)),
     shape((57, 37), (64, 37), (69, 42), (69, 48), (57, 48), sw=3),
     line((4, 51), (50, 51), sw=2),
     dot(10.5, 69.5), dot(22.5, 69.5), dash(35.5, 69.5, 53.5, 69.5), dot(67.5, 69.5))

icon('Giraffe',
     line((53, 14), (53, 4)), line((62, 14), (62, 4)),
     shape((48, 16), (36, 10), (40, 18), (48, 22)),
     shape((48, 23), (2, 69), (2, 78), (36, 78), (36, 59), (56, 39)),
     shape((48, 14), (62, 14), (78, 30), (78, 38), (74, 42), (68, 42), (56, 36), (48, 28)),
     dash(14.5, 68.5, 23.5, 59.5), dash(32.5, 50.5, 41.5, 41.5), dot(57.5, 24.5))

_ear = shape((17, 6), (22, 6), (25, 9), (25, 14), (22, 17), (17, 17), (14, 14), (14, 9))
icon('Hippo', _ear, mir(_ear),
     shape((29, 12), (52, 12), (62, 22), (62, 40), (19, 40), (19, 22)),
     shape((18, 38), (63, 38), (72, 47), (72, 64), (9, 64), (9, 47)),
     line((3, 64), (78, 64)), line((12, 71), (34, 71), sw=3), line((50, 71), (66, 71), sw=3),
     line((30, 77), (46, 77), sw=3),
     dot(29.5, 27.5), dot(51.5, 27.5), dot(30.5, 51.5), dot(50.5, 51.5))

_legs = [line((18, 44), (10, 44), (4, 38)), line((18, 54), (4, 54)), line((18, 62), (12, 62), (4, 70)),
         line((31, 18), (28, 9), (20, 5))]
icon('Insect', *_legs, *[mir(l) for l in _legs],
     shape((28, 18), (53, 18), (59, 24), (59, 38), (22, 38), (22, 24)),
     shape((18, 38), (63, 38), (63, 62), (51, 74), (30, 74), (18, 62)),
     line((40.5, 38), (40.5, 74), sw=3),
     dot(31.5, 27.5), dot(49.5, 27.5))

icon('Jet',
     shape((36, 31), (52, 15), (57, 15), (57, 31)),
     shape((3, 38), (10, 31), (57, 31), (57, 50), (10, 50), (3, 43)),
     shape((24, 50), (42, 68), (53, 68), (44, 50)),
     dot(11.5, 40.5), dash(21.5, 40.5, 30.5, 40.5), dash(40.5, 40.5, 49.5, 40.5),
     dash(65.5, 40.5, 74.5, 40.5))

icon('Kite',
     shape((40.5, 8), (21, 27.5), (23, 31), (40, 65), (41, 65), (58, 31), (60, 27.5), sw=0, stroke=None, check=False),
     line((40.5, 16), (40.5, 63), sw=3), line((23, 31.5), (58, 31.5), sw=3),
     line((23, 31), (40, 65), (41, 65), (58, 31)),
     line((40.5, 65), (40.5, 71), (45.5, 76), (54.5, 76), (60.5, 70), (69.5, 70), (75.5, 76), sw=3),
     dash(21.5, 23.5, 32.5, 12.5), dot(40.5, 4.5), dash(48.5, 12.5, 59.5, 23.5))

icon('Laboratory',
     shape((3, 12), (18, 12), (18, 60), (14, 64), (7, 64), (3, 60)), line((3, 44), (18, 44), sw=2),
     shape((28, 8), (38, 8), (38, 34), (45, 48), (45, 64), (21, 64), (21, 48), (28, 34)),
     line((26, 8), (40, 8)), line((22, 46), (44, 46), sw=2),
     shape((48, 24), (63, 24), (63, 60), (59, 64), (52, 64), (48, 60)), line((48, 44), (63, 44), sw=2),
     shape((63, 12), (78, 12), (78, 60), (74, 64), (67, 64), (63, 60)), line((63, 44), (78, 44), sw=2),
     line((3, 73), (78, 73)),
     dot(10.5, 56.5), dash(28.5, 56.5, 37.5, 56.5), dot(55.5, 56.5), dot(70.5, 56.5))

_mear = shape((17, 38), (9, 38), (9, 50), (17, 50))
icon('Mustache', _mear, mir(_mear),
     shape((17, 28), (64, 28), (64, 63), (50, 77), (31, 77), (17, 63)),
     shape((21, 3), (60, 3), (60, 24), (21, 24)),
     shape((5, 22), (76, 22), (76, 30), (5, 30)),
     line((36, 30), (36, 41), (39, 44), (42, 44), (45, 41), (45, 30)),
     line((35.5, 64.5), (38.5, 67.5), (42.5, 67.5), (45.5, 64.5), sw=3),
     dash(23.5, 56.5, 35.5, 52.5), dash(45.5, 52.5, 57.5, 56.5))

icon('Net',
     shape((10, 34), (45, 34), (35, 64), (20, 64)),
     line((22, 34), (39, 51), sw=3), line((10, 34), (36, 60), sw=3), line((14, 46), (32, 64), sw=3),
     line((33, 34), (16, 51), sw=3), line((45, 34), (19, 60), sw=3), line((41, 46), (23, 64), sw=3),
     line((66.5, 4), (66.5, 16), sw=3),
     dash(8.5, 26.5, 46.5, 26.5), dot(66.5, 26.5, 5))

_player = [
    shape((11.5, 11.5), (17.5, 11.5), (20.5, 14.5), (20.5, 20.5), (17.5, 23.5), (11.5, 23.5), (8.5, 20.5), (8.5, 14.5), sw=3),
    shape((9.5, 23.5), (19.5, 23.5), (23.5, 27.5), (23.5, 33.5), (5.5, 33.5), (5.5, 27.5), sw=3),
    line((16.5, 30.5), (25.5, 21.5), sw=3),
    shape((4.5, 47.5), (24.5, 47.5), (24.5, 61.5), (4.5, 61.5), sw=3),
    line((14.5, 61.5), (14.5, 73.5), sw=3), line((9.5, 73.5), (19.5, 73.5), sw=3)]
icon('Orchestra', *[shift(s, d) for d in (0, 26, 52) for s in _player],
     *[dash(8.5 + d, 40.5, 20.5 + d, 40.5) for d in (0, 26, 52)])

icon('Paddle',
     shape((36, 6), (45, 6), (50, 11), (50, 18), (45, 23), (36, 23), (31, 18), (31, 11)),
     shape((32, 23), (49, 23), (55, 29), (55, 34), (26, 34), (26, 29)),
     shape((7, 51), (74, 51), (62, 63), (19, 63)),
     line(*[(10.5 + 6 * i, 71.5 + 3 * (i % 2)) for i in range(11)], sw=3),
     dot(5.5, 42.5), dash(16.5, 42.5, 33.5, 42.5), dash(47.5, 42.5, 64.5, 42.5), dot(75.5, 42.5))

icon('Quarterback',
     line((4, 50), (4, 64), (9, 69), (29, 69), (42, 56)), line((4, 58), (40, 58), sw=3),
     line((20, 50), (20, 69), sw=3),
     shape((20, 32), (20, 22), (36, 6), (60, 6), (77, 23), (77, 58), (68, 67), (52, 67), (41, 56), (41, 36), (37, 32)),
     dash(5.5, 42.5, 12.5, 42.5), dash(23.5, 42.5, 32.5, 42.5), dot(48.5, 42.5), dash(59.5, 42.5, 68.5, 42.5))

_rear = shape((15, 36), (5, 36), (5, 55), (15, 55))
icon('Robot', line((40.5, 22), (40.5, 12), sw=3),
     shape((38, 3), (43, 3), (46, 6), (46, 11), (43, 14), (38, 14), (35, 11), (35, 6)),
     _rear, mir(_rear), shape((29, 68), (52, 68), (52, 77), (29, 77)),
     shape((15, 22), (66, 22), (66, 68), (15, 68)),
     dot(25.5, 45.5), dash(37.5, 45.5, 43.5, 45.5), dot(55.5, 45.5))

icon('Submarine',
     line((42, 17), (42, 6), (52, 6)),
     shape((34, 31), (34, 18), (50, 18), (50, 31)),
     shape((14, 40), (4, 30), (4, 61), (14, 51)),
     shape((28, 29), (62, 29), (76, 43), (76, 48), (62, 62), (28, 62), (14, 55), (14, 36)),
     dot(29.5, 45.5), dot(44.5, 45.5), dot(59.5, 45.5))

_sheet_a = ((20, 38), (14, 32), (8, 38), (8, 4), (73, 4), (73, 38), (67, 32), (61, 38))
_sheet_b = ((20, 47), (14, 41), (8, 47), (8, 77), (73, 77), (73, 47), (67, 41), (61, 47))
icon('Tape',
     shape(*_sheet_a, sw=0, stroke=None), shape(*_sheet_b, sw=0, stroke=None),
     shape((20, 36), (61, 36), (61, 49), (20, 49), sw=0, stroke=None),
     line(*_sheet_a), line(*_sheet_b),
     dash(27.5, 42.5, 53.5, 42.5))

icon('Unicorn',
     shape((34, 14), (18, 14), (22, 22), (8, 29), (14, 32), (4, 42), (10, 45), (2, 61), (10, 65), (6, 77), (30, 77), (30, 26)),
     shape((37, 20), (37, 5), (48, 16), (48, 20)),
     shape((32, 18), (50, 18), (57, 25), (72, 55), (72, 64), (66, 70), (58, 70), (48, 60), (44, 60), (44, 77), (20, 77), (20, 30)),
     dot(36.5, 36.5), dot(48.5, 31.5), dash(62.5, 16.5, 73.5, 5.5))

icon('Vacuum',
     line((67, 18), (71, 6), (78, 6)),
     shape((52, 50), (62, 20), (74, 20), (64, 50)),
     shape((41, 64), (41, 54), (48, 47), (62, 47), (70, 55), (70, 64)),
     dot(6.5, 72.5), dot(18.5, 72.5), dot(30.5, 72.5), dash(43.5, 72.5, 67.5, 72.5))

icon('Wand',
     shape((26, 34), (78, 34), (78, 49), (26, 49)),
     shape((18.5, 17), (24.5, 35), (34.5, 35), (26.5, 43), (30.5, 55), (18.5, 49),
           (6.5, 55), (10.5, 43), (2.5, 35), (12.5, 35)),
     line((18.5, 4), (18.5, 9), sw=3), line((31.5, 22.5), (36.5, 17.5), sw=3), line((5.5, 22.5), (2.5, 19.5), sw=3),
     line((18.5, 58), (18.5, 63), sw=3), line((34.5, 58.5), (39.5, 63.5), sw=3),
     dot(18.5, 41.5), dash(41.5, 41.5, 50.5, 41.5), dash(62.5, 41.5, 71.5, 41.5))

icon('X-ray',
     shape((27, 20), (33, 14), (39, 20), (27, 32)),
     shape((10, 28), (6, 20), (6, 5), (27, 5), (27, 54), (78, 54), (78, 71), (16, 71), (10, 65)),
     line((13, 5), (13, 16), sw=3), line((20, 5), (20, 16), sw=3),
     shape((67, 6), (49, 24), (58, 24), (50, 40), (70, 20), (60, 20)),
     dash(18.5, 30.5, 18.5, 46.5), dot(18.5, 62.5), dot(31.5, 62.5), dash(45.5, 62.5, 66.5, 62.5))

_post = shape((3, 26), (10, 19), (11, 19), (18, 26), (18, 71), (3, 71))
icon('Yard',
     line((57, 33), (63, 33)), line((57, 62), (63, 62)),
     _post, shift(_post, 39), shift(_post, 60),
     line((30.5, 50), (30.5, 76), sw=3), line((24.5, 58.5), (30.5, 64.5), (36.5, 58.5), sw=3),
     shape((27.5, 37.5), (33.5, 37.5), (37.5, 41.5), (37.5, 47.5), (33.5, 51.5), (27.5, 51.5), (23.5, 47.5), (23.5, 41.5), sw=3),
     line((3, 77), (78, 77), sw=3),
     dash(10.5, 34.5, 10.5, 60.5), dot(30.5, 44.5), dash(49.5, 34.5, 49.5, 60.5), dash(70.5, 34.5, 70.5, 60.5))

icon('Zebra',
     line((12, 36), (4, 44), (4, 56)),
     shape((12, 36), (16, 32), (36, 32), (46, 22), (60, 22), (60, 77), (49, 77), (49, 57), (24, 57), (24, 77), (12, 77)),
     line((12, 66), (24, 66), sw=3), line((49, 66), (60, 66), sw=3),
     shape((46, 12), (46, 3), (55, 12)), shape((75, 12), (75, 3), (66, 12)),
     shape((57, 10), (57, 4), (64, 4), (64, 10), fill=BLACK),
     shape((46, 10), (75, 10), (75, 28), (69, 40), (69, 48), (52, 48), (52, 40), (46, 28)),
     line((52, 38), (69, 38), sw=3),
     dash(20.5, 48.5, 28.5, 40.5), dash(35.5, 48.5, 43.5, 40.5), dot(55.5, 21.5), dot(65.5, 21.5))


def double(c):
    if c['k'] == 'circle':  # even-width dots cannot centre on a pixel, so use 2r+1
        return dict(c, c=tuple(v * 2 + .5 for v in c['c']), r=c['r'] * 2 + 1)
    return dict(c, sw=c['sw'] * 2, pts=tuple((x * 2, y * 2) for x, y in c['pts']))

# ---------------------------------------------------------------- validation
def validate(letter, name, cmds, size=80):
    errs = []
    marks = [c.get('mark') for c in cmds]
    n = len(MORSE[letter])
    if ''.join(m or '' for m in marks) != MORSE[letter] or None in marks[-n:]:
        errs.append('marks do not spell %s as the last commands' % MORSE[letter])
    for c in cmds:
        if c['k'] == 'circle':
            continue
        p = c['pts']
        for x, y in p:
            if x * 2 % 1 or y * 2 % 1:
                errs.append('off half-pixel grid %s' % ((x, y),))
            if not (c['sw'] / 2 <= x <= size - c['sw'] / 2 and c['sw'] / 2 <= y <= size - c['sw'] / 2):
                errs.append('stroke clipped by canvas at %s' % ((x, y),))
        if not c['check']:
            continue
        for a, b in zip(p, p[1:] + (() if c['open'] else p[:1])):
            dx, dy = abs(a[0] - b[0]), abs(a[1] - b[1])
            if dx and dy and not any(dx * q == dy * r for q, r in ((1, 1), (1, 2), (2, 1), (1, 3), (3, 1))):
                errs.append('angle %g:%g %s-%s' % (dx, dy, a, b))
    return ['%s: %s' % (name, e) for e in errs]


# ---------------------------------------------------------------- output
def svg(cmds, size=80, mark=MARK):
    o = ['<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" viewBox="0 0 %d %d">'
         '<g stroke-linecap="round" stroke-linejoin="round">' % ((size,) * 4)]
    for c in cmds:
        if c['k'] == 'circle':
            o.append('<circle cx="%g" cy="%g" r="%g" fill="%s"/>' % (*c['c'], c['r'] + .5, mark))
        else:
            d = 'M' + 'L'.join('%g %g' % p for p in c['pts']) + ('' if c['open'] else 'z')
            stroke = mark if c.get('mark') else c['stroke']
            o.append('<path d="%s" fill="%s"%s/>' % (d, c['fill'] or 'none',
                     ' stroke="%s" stroke-width="%d"' % (stroke, c['sw']) if stroke else ''))
    return '\n'.join(o) + '\n</g></svg>\n'

def argb8(h):
    return 0 if not h else 0xC0 | sum((int(h[i:i + 2], 16) // 85) << s for i, s in ((1, 4), (3, 2), (5, 0)))

def pdc(cmds, size=80):
    # Pebble coordinates name pixel centres, so SVG (0.5, 0.5) is Pebble (0, 0).
    body = struct.pack('<BBhhH', 1, 0, size, size, len(cmds))
    for c in cmds:
        if c['k'] == 'circle':
            x, y = (int(v - .5) for v in c['c'])
            body += struct.pack('<BBBBBHHhh', 2, 0, 0, 0, argb8(MARK), c['r'], 1, x, y)
        else:  # type 3 = precise path, 1/8 px units
            body += struct.pack('<BBBBBHH', 3, 0, argb8(c['stroke']), c['sw'], argb8(c['fill']), c['open'], len(c['pts']))
            for p in c['pts']:
                body += struct.pack('<hh', *(int((v - .5) * 8) for v in p))
    return b'PDCI' + struct.pack('<I', len(body)) + body

if __name__ == '__main__':
    sets = [(l, n, z, c if z == 80 else [double(x) for x in c])
            for l, (n, c) in sorted(ICONS.items()) for z in (80, 160)]
    errs = [e for l, n, z, c in sets for e in validate(l, '%s %dpx' % (n, z), c, z)]
    if sorted(ICONS) != sorted(MORSE):
        errs.append('missing letters: %s' % (set(MORSE) - set(ICONS)))
    if errs:
        sys.exit('\n'.join(errs))
    out_svg, out_pdc = os.path.join(HERE, 'svg'), os.path.join(HERE, '..', 'resources', 'icons')
    for d in (out_svg, out_pdc):
        os.makedirs(d, exist_ok=True)
    for l, n, z, c in sets:
        with open(os.path.join(out_svg, '%s_%dpx.svg' % (n, z)), 'w', newline='\n') as f:
            f.write(svg(c, z))
        with open(os.path.join(out_pdc, l + ('.pdc' if z == 80 else '~color.pdc')), 'wb') as f:
            f.write(pdc(c, z))
    print('%d icons ok' % len(sets))
