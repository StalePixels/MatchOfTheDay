#!/usr/bin/env python3
"""Paints the loading screen.

  usage: tools/art/loading.py          needs Pillow
"""
import math
import random

import source
from canvas import Canvas, black_white, ink, polygon, rect, sheet
from palette import LOADING as L

bits, at = source.loading()


def colour(x, y):
    a = at[y // 8 * 32 + x // 8]
    return a & 7 if bits[y][x] else a >> 3 & 7


def shaded(c, area, r, light, spread, lines=4.0):
    """A round thing: the light falls from `light`, the raster of the original is the
    shade, and its lines stay."""
    for x, y in area:
        k = colour(x, y)
        n = sum(0 <= x + i < 256 and 0 <= y + j < 192 and colour(x + i, y + j) in (0, 4) and (x + i, y + j) in area
                for i, j in ((1, 0), (-1, 0), (0, 1), (0, -1)))
        t = 0
        m = 0
        for j in range(-2, 2):
            for i in range(-2, 2):
                if (x + i, y + j) in area:
                    m += 1
                    t += colour(x + i, y + j) in (0, 4)
        t = t / m if m else 0
        v = 2 + math.hypot(x - light[0], y - light[1]) / spread + t * len(r) * .55
        if k in (0, 4) and n >= 2:
            v += lines
        c.put(x, y, r[max(0, min(len(r) - 1, int(v)))])


def main():
    dice = random.Random(5)
    c = Canvas(256, 192, 0)
    # a night in the stadium: the stand, its people and two lamps
    for x, y in rect(0, 0, 255, 103):
        d = min(math.hypot(x - 20, y + 20), math.hypot(x - 236, y + 20)) / 150
        c.put(x, y, L['night'][max(0, min(15, int(13 - d * 13 - y / 30)))])
    for x, y in rect(0, 62, 255, 98):
        if (x + y // 3 * 2) % 4 != 3 and y % 4 != 3:
            c.put(x, y, L['crowd'][dice.randrange(5)] if dice.random() < .75 else L['crowd'][5])
        else:
            c.put(x, y, L['night'][0])
    for x in range(256):                        # the roof, and the boards
        for y in range(56, 62):
            c.put(x, y, L['night'][(y - 56) // 2])
        for y in range(97, 104):
            c.put(x, y, L['plate'][5 + (y > 101)] if x // 32 % 2 else L['white'][3 + (y > 101) * 2])
    # the pitch: stripes that go away from us
    for x, y in rect(0, 104, 255, 191):
        far = (y - 96) / 96
        s = L['grass'] if int((x - 128) / (10 + 40 * far) + 100.5) % 2 else L['stripe']
        v = 13 - far * 9 + dice.random() * 2
        c.put(x, y, s[max(0, min(15, int(v)))])

    # the words
    for x, y in ink(bits, rect(0, 0, 112, 37)):
        top, high = (4, 9) if y < 14 else (16, 5) if y < 22 else (24, 12)
        c.put(x, y, L['gold'][max(0, min(10, (y - top) * 10 // high))])
    letters = ink(bits, rect(0, 0, 112, 37))
    for x, y in letters:
        if (x + 1, y + 1) not in letters:
            c.put(x + 1, y + 1, L['black'][0])
    # the three letters in their boxes, and three bars
    for x, y in rect(9, 65, 59, 78):
        if colour(x, y) == 7:
            c.put(x, y, L['white'][(y - 65) // 3])
    for x, y in rect(8, 79, 54, 82):
        k = {5: 'cyan', 2: 'red', 4: 'green'}.get(colour(x, y))
        if k:
            c.put(x, y, L[k][0])
    boxes = {p for p in rect(9, 65, 59, 78) if colour(*p) == 7}
    for y in range(65, 79):                     # what the boxes hold is black
        xs = [x for x in range(9, 60) if (x, y) in boxes]
        for x in range(min(xs, default=1), max(xs, default=0)):
            if (x, y) not in boxes and any((i, y) in boxes for i in range(x - 4, x)) and any((i, y) in boxes for i in range(x + 1, x + 5)):
                c.put(x, y, L['black'][0])

    # the plate with the names
    plate = rect(8, 112, 119, 135)
    for x, y in rect(10, 114, 122, 138):
        c.put(x, y, L['shadow'][1])
    c.rows(plate, L['plate'][:6])
    c.edge(plate, L['white'][0], L['navy'][3])
    for x, y in rect(9, 113, 118, 134):
        if colour(x, y) in (0, 1):
            c.put(x, y, L['navy'][(y - 113) // 5])
    # the sign of the publisher
    sign = {p for p in rect(12, 143, 97, 190) if colour(*p) == 7}
    for x, y in sign:
        for p in ((x + 1, y + 1), (x + 2, y + 2), (x + 1, y + 2)):
            if p not in sign and p[1] < 192:
                c.put(*p, L['shadow'][2])
    for x, y in sign:
        c.put(x, y, L['white'][min(9, (y - 143) // 6)])

    # the player's shadow on the grass
    for x, y in polygon((150, 186), (200, 178), (250, 184), (246, 191), (150, 191)):
        if y > 176:
            c.put(x, y, L['shadow'][(x + y) % 2])

    # --- the player
    area = lambda k, *b: {p for p in rect(*b) if colour(*p) == k}

    def body(k, x0, y0, x1, y1, reach=9):
        """The pixels of a colour, and the black ones that it holds."""
        a = area(k, x0, y0, x1, y1)
        out = set(a)
        for y in range(y0, y1 + 1):
            xs = [x for x in range(x0, x1 + 1) if (x, y) in a]
            for x in range(min(xs, default=1), max(xs, default=0)):
                if colour(x, y) in (0, 1, 4) and any((i, y) in a for i in range(x - reach, x)) and any((i, y) in a for i in range(x + 1, x + reach + 1)):
                    out.add((x, y))
        return out

    # legs and socks
    legs = body(6, 158, 112, 236, 176, 3)
    lower = {p for p in legs if p[0] < 190 or p[1] < 132 and p[0] < 192}
    shaded(c, lower, L['skin'], (166, 134), 9, 2)
    shaded(c, legs - lower, L['skin'], (204, 118), 8, 2)
    socks = {p for p in area(7, 176, 96, 238, 191)}
    for x, y in socks:
        v = (x - 218) / 5 + 2 if y < 140 else (y - 160 - (x - 180) * .5) / 5 + 2
        c.put(x, y, L['white'][max(0, min(9, int(v)))])
    for x, y in rect(178, 158, 200, 180):       # the rings of the sock
        if colour(x, y) == 4 and (x - 178) * .45 + 160 < y + 4 and x < 196 and y < 172:
            c.put(x, y, L['shorts'][6])
    # boots
    for box in ((216, 92, 243, 105), (215, 180, 235, 191)):
        for x, y in rect(*box):
            k = colour(x, y)
            row = [i for i in range(box[0], box[2] + 1) if colour(i, y) == 7 or (box[1] > 150 and colour(i, y) == 0)]
            if row and min(row) <= x <= max(row):
                if k == 7:
                    c.put(x, y, L['boot'][0])
                elif k == 0:
                    c.put(x, y, L['boot'][3 + (y - box[1]) // 3])
    # shorts
    shorts = body(3, 147, 86, 214, 136)
    shaded(c, shorts, L['shorts'], (168, 112), 9, 4)
    for x, y in rect(150, 90, 192, 108):        # the band between shirt and shorts
        if colour(x, y) == 0 and (x, y) not in shorts and 122 - (x - 150) * .36 > y > 108 - (x - 150) * .42:
            c.put(x, y, L['shorts'][11])
    # shirt
    shirt = body(5, 112, 30, 200, 104) | {p for p in rect(118, 47, 126, 56) if colour(*p) == 1}
    shaded(c, shirt, L['shirt'], (150, 52), 11, 4)
    # arms
    left = body(6, 74, 56, 113, 77)
    shaded(c, left, L['skin'], (96, 60), 9, 3)
    right = body(6, 199, 40, 250, 54)
    shaded(c, right, L['skin'], (212, 42), 9, 3)
    # head
    face = body(6, 137, 8, 164, 40)
    hair = set()
    for x, y in rect(134, 0, 166, 22):
        if colour(x, y) == 0:
            row = [i for i in range(134, 167) if colour(i, y) == 6]
            if row and min(row) < x < max(row):
                hair.add((x, y))
    hair |= {p for p in area(6, 134, 0, 166, 22) if p[1] < 9 or p[0] < 137}
    skin = {p for p in face if p[1] > 8 and p not in hair} | area(6, 143, 9, 163, 40)
    skin |= {(x, y) for x, y in rect(137, 18, 146, 26) if colour(x, y) == 6}
    for x, y in skin:
        v = 1 + (x - 142) / 5 + (y > 33) * 3 + (x < 143) * 2
        c.put(x, y, L['skin'][max(0, min(9, int(v)))])
    for x, y in rect(143, 9, 163, 40):          # eyes, nose, mouth
        if colour(x, y) == 0 and (x, y) not in hair and any((i, y) in skin for i in range(137, x)) and any((i, y) in skin for i in range(x + 1, 168)):
            c.put(x, y, L['hair'][5] if y < 26 else L['skin'][11])
    for x, y in hair:
        v = 2 + (y / 5) + (x - 145) / 10 + (dice.random() < .25) * 1.5 - (y < 3) * 2
        c.put(x, y, L['hair'][max(0, min(7, int(v)))])
    for x in range(152, 160):
        if colour(x, 33) == 0:
            c.put(x, 33, L['shorts'][9])

    # the ball
    ball = {(x, y) for x, y in rect(132, 172, 171, 191) if math.hypot(x - 151.5, y - 191.5) < 18}
    for x, y in ball:
        if colour(x, y) == 0:
            v = L['black'][0]
        else:
            v = L['white'][max(0, min(9, int(math.hypot(x - 146, y - 180) / 3.2)))]
        c.put(x, y, v)
    im = c.save('loading/screen', L)
    sheet('loading', [(black_white(bits), im)], 4, across=1)


main()
