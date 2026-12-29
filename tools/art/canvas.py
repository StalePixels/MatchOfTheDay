"""A picture of palette indexes, and the ways to paint on it."""

from PIL import Image

from palette import TRANSPARENT, full
from source import ROOT


class Canvas:
    def __init__(self, w, h, fill=TRANSPARENT):
        self.w, self.h = w, h
        self.p = [[fill] * w for _ in range(h)]

    def put(self, x, y, c):
        if 0 <= x < self.w and 0 <= y < self.h:
            self.p[y][x] = c

    def rows(self, area, colours, y0=None, y1=None):
        """An area in colours from its top to its bottom."""
        if not area:
            return
        y0 = min(y for x, y in area) if y0 is None else y0
        y1 = max(y for x, y in area) if y1 is None else y1
        for x, y in area:
            self.put(x, y, colours[level(y, y0, y1, len(colours))])

    def columns(self, area, colours, x0=None, x1=None):
        if not area:
            return
        x0 = min(x for x, y in area) if x0 is None else x0
        x1 = max(x for x, y in area) if x1 is None else x1
        for x, y in area:
            self.put(x, y, colours[level(x, x0, x1, len(colours))])

    def slope(self, area, colours, dx, dy):
        """In colours along a direction: the light comes from its start."""
        if not area:
            return
        v = [x * dx + y * dy for x, y in area]
        a, b = min(v), max(v)
        for (x, y), n in zip(area, v):
            self.put(x, y, colours[level(n, a, b, len(colours))])

    def edge(self, area, light, dark):
        """A light line at the top and left of an area, a dark one at the others."""
        for x, y in area:
            if (x, y - 1) not in area or (x - 1, y) not in area:
                self.put(x, y, light)
            elif (x, y + 1) not in area or (x + 1, y) not in area:
                self.put(x, y, dark)

    def fill(self, area, c):
        for x, y in area:
            self.put(x, y, c)

    def save(self, name, *sets):
        im = Image.new('P', (self.w, self.h))
        im.putpalette(full(*sets))
        im.putdata([c for r in self.p for c in r])
        path = ROOT / 'art' / (name + '.png')
        path.parent.mkdir(parents=True, exist_ok=True)
        im.save(path)
        return im


def level(v, a, b, n):
    if b <= a:
        return 0
    return max(0, min(n - 1, int((v - a) * n / (b - a + 1))))


def rect(x0, y0, x1, y1):
    """Both ends are in it."""
    return {(x, y) for y in range(y0, y1 + 1) for x in range(x0, x1 + 1)}


def flood(bits, x, y, inside=None):
    """The pixels that join with x, y and have its value."""
    v, out, todo = bits[y][x], set(), [(x, y)]
    while todo:
        x, y = p = todo.pop()
        if p in out or not (0 <= y < len(bits) and 0 <= x < len(bits[0])) or bits[y][x] != v:
            continue
        if inside and p not in inside:
            continue
        out.add(p)
        todo += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
    return out


def ink(bits, area, value=1):
    return {(x, y) for x, y in area if bits[y][x] == value}


def polygon(*points):
    """The pixels in a polygon."""
    xs, ys = [p[0] for p in points], [p[1] for p in points]
    im = Image.new('1', (max(xs) + 1, max(ys) + 1))
    from PIL import ImageDraw
    ImageDraw.Draw(im).polygon(points, fill=1, outline=1)
    px = im.load()
    return {(x, y) for y in range(im.height) for x in range(im.width) if px[x, y]}


def tone(bits, x, y, r=2, area=None):
    """How much of the pixels around are set, 0 to 1."""
    n = s = 0
    for j in range(y - r, y + r):
        for i in range(x - r, x + r):
            if 0 <= j < len(bits) and 0 <= i < len(bits[0]) and (area is None or (i, j) in area):
                n += 1
                s += bits[j][i]
    return s / n if n else 0


def sheet(name, pairs, scale=4, back=(70, 90, 120), across=4):
    """The original beside ours, enlarged, in build/."""
    w = max(p[0].width + p[1].width for p in pairs) * scale + 12
    h = max(p[0].height for p in pairs) * scale + 8
    out = Image.new('RGB', (w * across, h * ((len(pairs) + across - 1) // across)), back)
    for i, (a, b) in enumerate(pairs):
        x, y = i % across * w + 4, i // across * h + 4
        for im in (a, b):
            big = im.convert('RGB').resize((im.width * scale, im.height * scale), Image.NEAREST)
            m = None
            if im.mode == 'P':
                m = im.point([0 if k == TRANSPARENT else 255 for k in range(256)], 'L').resize(big.size, Image.NEAREST)
            out.paste(big, (x, y), m)
            x += big.width + 4
    path = ROOT / 'build' / 'sheets' / (name + '.png')
    path.parent.mkdir(parents=True, exist_ok=True)
    out.save(path)


def black_white(bits):
    im = Image.new('L', (len(bits[0]), len(bits)))
    im.putdata([255 * v for r in bits for v in r])
    return im
