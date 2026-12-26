"""Draws the store icons, banner and the watch's menu icon from the Dog in art/build_icons.py.
The mascot is that dog with its dash of a body stretched. Needs Pillow."""
import os, re, sys
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, '..')
sys.path.insert(0, os.path.join(ROOT, 'art'))
from build_icons import BLACK, ICONS, MARK

MINT = '#AAFFAA'
SS = 8  # drawn this many times too big, then shrunk


def stretched_dog(dx):
    tail, body, *rest = ICONS['D'][1]
    move = lambda c, start: (dict(c, c=(c['c'][0] + dx, c['c'][1])) if c['k'] == 'circle' else
                             dict(c, pts=[(x + dx * (x > start), y) for x, y in c['pts']]))
    # Everything but the tail, the back legs and the dash's near end moves.
    return [tail, move(body, 30)] + [move(c, 20 if c.get('mark') == '-' else 0) for c in rest]


def stroke(d, pts, width, colour):
    for a, b in zip(pts, pts[1:]):
        d.line((a, b), fill=colour, width=round(width))
    for x, y in pts:
        r = width / 2
        d.ellipse((x - r, y - r, x + r, y + r), fill=colour)


def draw(d, cmds, left, top, scale):
    at = lambda p: ((left + p[0] * scale) * SS, (top + p[1] * scale) * SS)
    for c in cmds:
        if c['k'] == 'circle':
            (x, y), r = at(c['c']), (c['r'] + .5) * scale * SS
            d.ellipse((x - r, y - r, x + r, y + r), fill=MARK)
            continue
        pts = [at(p) for p in c['pts']]
        if c['fill']:
            d.polygon(pts, fill=c['fill'])
        stroke(d, pts if c['open'] else pts + pts[:1], c['sw'] * scale * SS, c['stroke'])


def text(d, words, left, top, unit, width):
    glyphs = re.findall(r'"([0-9A-F" ]+)", +// ([A-Z])\n', open(os.path.join(ROOT, 'src/c/glyphs.h')).read())
    glyphs = {l: g.replace('" "', '').strip('"').split() for g, l in glyphs}
    for ch in words:
        if ch == ' ':
            left += 7 * unit
            continue
        strokes = [[(int(s[i], 16), int(s[i + 1], 16)) for i in range(0, len(s), 2)] for s in glyphs[ch]]
        xs = [x for s in strokes for x, _ in s]
        for s in strokes:
            stroke(d, [((left + (x - min(xs)) * unit) * SS, (top + y * unit) * SS) for x, y in s], width * SS, BLACK)
        left += (max(xs) - min(xs) + 4) * unit
    return left - 4 * unit


def canvas(w, h):
    image = Image.new('RGB', (w * SS, h * SS), MINT)
    return image, ImageDraw.Draw(image)


def save(image, name):
    image.resize((image.width // SS, image.height // SS), Image.LANCZOS).save(os.path.join(HERE, name), optimize=True)


for size in (80, 144):
    dx, scale = 22, size / 114
    image, d = canvas(size, size)
    draw(d, stretched_dog(dx), (size - (80 + dx) * scale) / 2, (size - 81 * scale) / 2, scale)
    save(image, 'icon_%d.png' % size)

image, d = canvas(720, 320)
scale, dx = 2.5, 182
draw(d, stretched_dog(dx), 32, 26, scale)
measure = lambda words, unit: text(ImageDraw.Draw(Image.new('RGB', (1, 1))), words, 0, 0, unit, 1)
text(d, 'DASHHUND', 62, 45, 4.5, 10)  # standing on its back
stroke(d, [(30 * SS, 216 * SS), (690 * SS, 216 * SS)], 6 * SS, BLACK)
text(d, 'LEARN MORSE CODE', (720 - measure('LEARN MORSE CODE', 3)) / 2, 254, 3, 6)
save(image, 'banner.png')

# The menu icon is 25px and drawn by hand.
icon = Image.new('RGBA', (25, 25))
d = ImageDraw.Draw(icon)
for box in ((1, 11, 18, 16), (2, 17, 4, 19), (15, 17, 17, 19), (0, 8, 0, 10), (1, 10, 1, 11),
            (15, 6, 21, 12), (16, 5, 20, 5), (22, 9, 24, 11), (6, 17, 7, 18), (12, 17, 13, 18)):
    d.rectangle(box, fill='black')
d.rectangle((4, 13, 12, 14), fill='white')
d.rectangle((20, 7, 20, 8), fill='white')
d.line((17, 7, 17, 11), fill='white')
icon.save(os.path.join(ROOT, 'resources', 'menu_icon.png'))
