#!/usr/bin/env python3
"""Paints the office with its moving parts, the studio and the pitch.

  usage: tools/art/scenes.py [office] [studio] [pitch]      needs Pillow
"""
import math
import random
import sys

import source
from canvas import Canvas, black_white, flood, ink, level, polygon, rect, sheet, tone
from palette import COMMON as C, OFFICE as O, PITCH as P, STUDIO as S


def colour(bits, at, x, y):
    a = at[y // 8 * (len(bits[0]) // 8) + x // 8]
    return a & 7 if bits[y][x] else a >> 3 & 7


# --- the office ------------------------------------------------------------------------------

def office():
    bits, at = source.scene('scene/office')
    c = Canvas(256, 128, 0)
    k = [[colour(bits, at, x, y) for x in range(256)] for y in range(128)]
    of = lambda n, area: {p for p in area if k[p[1]][p[0]] == n}
    all_ = rect(0, 0, 255, 127)

    # the wall: light from the window, darker to the corner
    for x, y in of(6, all_):
        d = math.hypot(x - 165, (y - 30) * 1.3) / 150
        v = 2 + d * 6 + (2 if x > 232 else 0)
        if y > 88 and x < 233:
            v += (y - 88) / 5
        c.put(x, y, O['wall'][max(0, min(11, int(v)))])
    for y in range(0, 96):
        c.put(232, y, O['wall'][11])
        c.put(231, y, O['wall'][8])
    # what stands on the wall throws a shadow
    for box in ((104, 16, 119, 39), (208, 16, 223, 39)):
        for x, y in rect(box[0] + 2, box[1] + 2, box[2] + 2, box[3] + 2) | rect(88, 18, 90, 95):
            if k[y][x] == 6:
                c.put(x, y, O['wall'][min(11, 7 + (y > 60) * 2)])

    # the carpet
    for x, y in of(2, all_):
        v = (y - 94) / 5 + ((x * 7 + y * 13) % 11 == 0) + (1.5 if x > 232 else 0)
        c.put(x, y, O['carpet'][max(0, min(7, int(v)))])

    # the cupboard
    w = O['wood']
    cup = rect(0, 15, 87, 103)
    for x, y in of(3, cup) | of(0, cup):
        v = 2 + y / 26 + ((y * 5 + x // 9) % 7 == 0) * .8
        if x >= 84:
            v += 3
        c.put(x, y, w[min(10, int(v))])
    for y0, y1 in ((20, 40), (45, 64)):         # the shelves
        for x, y in rect(0, y0, 80, y1):
            v = 10 - (y - y0) / 5
            if x > 76:
                v += 1
            c.put(x, y, w[max(6, min(11, int(v)))])
        for x in range(81):
            c.put(x, y1, w[1])
            c.put(x, y1 + 1, w[3])
    for x0, x1 in ((0, 37), (41, 80)):          # the doors
        area = rect(x0, 67, x1, 100)
        c.edge(area, w[1], w[9])
        inner = rect(x0 + 4 if x0 else 0, 71, x1 - 4, 96)
        for x, y in inner:
            c.put(x, y, w[min(9, int(4 + (y - 71) / 9 + ((x + y // 6) % 9 == 0)))])
        c.edge(inner, w[8], w[2])
    for x, y in rect(0, 15, 87, 16):
        c.put(x, y, w[0 if y == 15 else 1])
    for y in range(16, 104):
        c.put(83, y, w[10])
        c.put(87, y, w[11])
    for x0 in (30, 43):                         # the knobs
        for x, y in rect(x0, 80, x0 + 5, 86):
            d = math.hypot(x - x0 - 2.2, y - 83)
            if d < 2.9:
                c.put(x, y, O['gold'][int(1 + d * 1.6 + (x + y > x0 + 86) * 2)])
    # cups and plates: gold and silver
    for (x0, x1, y0, y1), metal in {(0, 16, 22, 40): 'gold', (28, 44, 22, 40): 'silver', (52, 79, 22, 40): 'gold',
                                    (3, 20, 46, 64): 'gold', (25, 37, 46, 64): 'gold', (40, 48, 46, 64): 'silver', (54, 72, 46, 64): 'silver'}.items():
        for x, y in of(7, rect(x0, y0, x1, y1)):
            t = (x - x0) / (x1 - x0)
            v = 1 + abs(t - .35) * 8 + (y - y0) / 9
            c.put(x, y, O[metal][max(0, min(8, int(v)))])
        for x, y in rect(x0, y0 + 2, x1, y1 - 1):
            if k[y][x] == 3 and x0 < 60 and (x0, y0) in ((0, 22), (54, 46)):
                cx, cy = ((7, 32) if x0 == 0 else (63, 56))
                if math.hypot(x - cx, (y - cy)) < 7.5:
                    c.put(x, y, O[metal][7])

    # the list and the mirror
    for x, y in rect(104, 16, 119, 39):
        c.put(x, y, O['paper'][min(4, (y - 16) // 6)] if k[y][x] == 7 else O['silver'][6])
    c.edge(rect(104, 16, 119, 39), O['wood'][4], O['wood'][8])
    for x, y in rect(208, 16, 223, 39):
        c.put(x, y, O['glass'][max(0, min(5, (x + y - 224) // 7))] if k[y][x] == 7 else O['silver'][0])
    c.edge(rect(208, 16, 223, 39), O['gold'][2], O['gold'][7])
    for x0 in (110, 214):
        for x, y in ((x0, 15), (x0 + 1, 14), (x0 + 2, 14), (x0 + 3, 15)):
            c.put(x, y, O['silver'][5])

    # the window
    for x, y in rect(136, 8, 194, 55):
        c.put(x, y, O['frame'][1])
    sky = rect(138, 11, 190, 39)
    c.rows(sky, O['sky'])
    for x, y, r in ((150, 30, 5), (156, 28, 6), (163, 31, 5), (184, 18, 3), (188, 17, 4), (176, 35, 4), (182, 34, 5)):   # clouds
        for p in sky:
            d = math.hypot(p[0] - x, (p[1] - y) * 1.6)
            if d < r:
                c.put(*p, O['sky'][9 if d < r - 1.5 or p[1] < y else 7])
    for n, (x0, y0) in enumerate(((176, 24), (144, 16))):       # the sun, morning and noon
        for x, y in ink(bits, rect(x0, y0, x0 + 7, y0 + 7)):
            c.put(x, y, O['sun'][3 * n + min(2, level(y, 11, 39, 10) - (2 if n else 4))])
    for x, y in rect(137, 41, 191, 54):
        if k[y][x] == 4:
            v = 1 + (y - 41) / 4 + ((x * 3 + y * 5) % 7 == 0) * 1.5 - (k[y - 1][x] != 4) * 1.5
            c.put(x, y, O['bush'][max(0, min(5, int(v)))])
        else:
            c.put(x, y, O['bush'][6 if y > 43 else 7])
    for x in range(137, 192):
        c.put(x, 40, O['frame'][2])
    c.edge(rect(136, 8, 194, 55), O['frame'][0], O['frame'][5])
    c.edge(rect(137, 9, 191, 55), O['frame'][4], O['frame'][1])
    for y in range(10, 55):
        c.put(192, y, O['frame'][1])
        c.put(193, y, O['frame'][3])
    for x in range(133, 198):
        c.put(x, 56, O['frame'][0])
        c.put(x, 57, O['frame'][4])

    # the top of the desk: leather in a frame of wood
    for x, y in of(3, rect(0, 104, 255, 127)):
        v = (y - 104) / 3.2 + abs(x - 120) / 60
        c.put(x, y, O['desk'][min(9, int(v))])
    for y in range(104, 128):
        xs = [x for x in range(20, 236) if k[y][x] == 3 or (90 < x < 200)]
        for x in (min(xs), min(xs) + 1, max(xs) - 1, max(xs)):
            if k[y][x] == 3:
                c.put(x, y, O['gold'][6 if x in (min(xs), max(xs)) else 4])

    # the telephone
    for x, y in rect(47, 95, 71, 119):
        if k[y][x] == 5:
            v = 1 + (y - 95) / 7 + (0 if x < 55 else 1.4)
            c.put(x, y, O['phone'][min(6, int(v))])
        elif k[y][x] == 0:
            c.put(x, y, O['phone'][7])
    for y in range(104, 115):                   # its keys
        for x in range(56, 70):
            if k[y][x] == 0:
                c.put(x, y, O['paper'][1])
    for y in range(97, 113):
        c.put(49, y, O['phone'][0])

    # the computer
    b = O['beige']
    for x, y in rect(144, 72, 207, 127):
        if k[y][x] == 7:
            v = 1 + (y - 72) / 14 + (x - 150) / 30
            c.put(x, y, b[max(0, min(7, int(v)))])
        elif k[y][x] == 0:
            c.put(x, y, b[9])
    for x, y in rect(163, 75, 196, 102):        # the screen
        d = math.hypot((x - 176) / 17, (y - 86) / 14)
        c.put(x, y, O['tube'][3] if k[y][x] == 7 else O['tube'][2 if d < .5 else 1 if d < .95 else 0])
    for x, y in rect(163, 85, 164, 86):
        c.put(x, y, O['cursor'][0])
    for y in range(76, 82):
        c.put(192, y, O['tube'][2])
        c.put(193, y, O['tube'][2])
    c.edge(rect(160, 72, 199, 104), b[0], b[6])
    for x in range(154, 207):
        if k[105][x] == 7:
            c.put(x, 105, b[1])
    for x, y in rect(144, 120, 199, 127):       # the keys
        if k[y][x] == 0:
            c.put(x, y, b[7])
        else:
            c.put(x, y, b[2 + (y - 120) // 3])
    # cable, mouse and toy
    for x, y in of(7, rect(80, 106, 151, 127)):
        m = O['silver'] if x < 110 else b
        c.put(x, y, m[max(0, min(7, int(1 + (y - 106) / 5 + (x % 8) / 8)))])
    for x, y in rect(125, 119, 132, 127):
        if k[y][x] == 3:
            c.put(x, y, b[6])
    for x, y in rect(83, 113, 101, 119):
        if k[y][x] == 7:
            c.put(x, y, O['silver'][min(7, (y - 113) + (x % 4))])

    # his shoulders
    s = O['suit']
    for x, y in rect(88, 86, 143, 103):
        if k[y][x] == 0:
            v = 2 + (y - 88) / 5 + (1.5 if x > 116 else 0) - (k[y - 1][x] != 0) * 2
            c.put(x, y, s[max(0, min(7, int(v)))])
        elif k[y][x] == 6 and y > 88 and 92 < x < 139:
            c.put(x, y, s[0])
    for x, y in rect(114, 88, 118, 103):        # shirt and tie
        if k[y][x] == 0:
            c.put(x, y, O['tie'][x > 115])
        else:
            c.put(x, y, O['paper'][1])

    # the ball in the corner
    for x, y in rect(214, 86, 227, 96):
        if k[y][x] == 0 and x != 232:
            c.put(x, y, w[max(5, min(11, 8 + (x - 219) // 3 + (y - 90) // 3))])
    im = c.save('scene/office', C, O)
    sheet('office', [(black_white(bits), im)], 4, across=1)
    return c


def office_parts(c):
    """They stand on the scene, so what is behind them comes from there."""
    bits = source.grid(source.data('picture/toy'), 1)
    toy = Canvas(8, 54)
    for y in range(54):
        for x in range(8):
            sx, sy = (80 if y // 9 % 2 == 0 else 96) + x, 114 + y % 9
            behind = c.p[sy][sx]
            if behind not in O['desk']:
                behind = O['desk'][min(9, int((sy - 104) / 3.2 + abs(sx - 120) / 60))]
            toy.put(x, y, O['silver'][1 + y % 9 // 3 + (x % 3)] if bits[y][x] else behind)
    toy.save('picture/toy', C, O)
    bits = source.grid(source.data('picture/screen'), 1)
    ball = Canvas(8, 25)
    for y in range(25):
        for x in range(8):
            behind = c.p[90 + y % 5][230]
            ball.put(x, y, O['wood'][max(5, min(11, 8 + x // 3 + y % 5 // 3))] if bits[y][x] else behind)
    ball.save('picture/screen', C, O)


# --- the studio -----------------------------------------------------------------------------------

def body_rows(dark, x0, x1, y0, y1):
    """From the first dark pixel of each row, or of the rows beside it, to the last."""
    out = set()
    for y in range(y0, y1 + 1):
        xs = [x for x in range(x0, x1 + 1) if dark[y][x] or (y > y0 + 25 and (dark[y - 1][x] or (y < y1 and dark[y + 1][x])))]
        out |= {(x, y) for x in range(min(xs, default=1), max(xs, default=0) + 1)}
    return out


def suit(c, bits, area, r, light):
    """Cloth: the raster of the original as a tone, its lines as folds."""
    for x, y in area:
        n = sum(0 <= x + i < 256 and 0 <= y + j < 128 and bits[y + j][x + i] for i, j in ((1, 0), (-1, 0), (0, 1), (0, -1)))
        t = tone(bits, x, y, 2)
        v = 3 + (y - 45) / 14 + (x - light) / 22 + (t - .35) * 3
        if bits[y][x] and n >= 2:
            v += 4
        elif n >= 3 and not bits[y][x]:
            v += 1
        c.put(x, y, r[max(0, min(11, int(v)))])


def studio():
    bits, at = source.scene('scene/studio')
    k = [[colour(bits, at, x, y) for x in range(256)] for y in range(128)]
    dark = [[int(k[y][x] == 0 or (y >= 96 and k[y][x] == 5)) for x in range(256)] for y in range(128)]
    c = Canvas(256, 128, 0)
    all_ = rect(0, 0, 255, 127)
    # the wall, with light from two lamps
    for x, y in all_:
        d = min(math.hypot((x - 50) / 1.2, y - 40), math.hypot((x - 206) / 1.2, y - 40)) / 90
        v = 12 - d * 11 - (y > 80) * 1
        c.put(x, y, S['back'][max(0, min(15, int(v)))])
    for x in range(0, 256, 32):                 # panels
        for y in range(96):
            c.put(x, y, S['back'][max(0, S['back'].index(c.p[y][x]) - 2)])
    # the desk
    for x, y in rect(0, 96, 255, 127):
        v = 1 + (y - 96) / 4 + abs(x - 128) / 60
        c.put(x, y, S['desk'][min(11, int(v))])
    for x in range(256):
        c.put(x, 96, S['desk'][0])
        c.put(x, 97, S['desk'][1])
        c.put(x, 120, S['gold'][7])
        c.put(x, 121, S['gold'][9])
    # the sign
    sign = rect(86, 6, 169, 65)
    for x, y in rect(88, 9, 172, 68) - sign:
        if y < 96:
            c.put(x, y, S['back'][max(0, S['back'].index(c.p[y][x]) - 4)])
    c.slope(sign, S['sign'], .3, 1)
    c.edge(sign, S['steel'][0], S['steel'][4])
    c.edge(rect(87, 7, 168, 64), S['steel'][2], S['steel'][1])
    for x, y in rect(88, 8, 167, 63):
        if k[y][x] == 7:
            top, high = (19, 9) if y < 29 else (31, 5) if y < 37 else (39, 11)
            c.put(x, y, S['gold'][max(0, min(8, (y - top) * 8 // high))])
            if k[y + 1][x + 1] != 7:
                c.put(x + 1, y + 1, S['sign'][7])

    # the man at the left
    back = flood(dark, 30, 20, rect(0, 0, 85, 95))
    man = {p for p in rect(14, 8, 84, 95) - back if p[1] < 45} | body_rows(dark, 14, 83, 45, 95)
    low = rect(15, 96, 82, 106)
    low = {(x, y) for x, y in low if 15 + max(0, y - 96) * 2.6 < x < 82 - max(0, y - 96) * 1.9 and y < 104}
    neck = polygon((41, 44), (60, 44), (62, 52), (52, 70), (40, 52))
    head = {p for p in man if p[1] < 51 and 35 < p[0] < 65 and not (p[1] > 44 and (p[0] < 40 or p[0] > 61))}
    suit(c, bits, (man - head) | low, S['grey'], 30)
    shirt = neck & man
    for x, y in shirt - head:
        c.put(x, y, S['shirt'][min(5, (x - 42) // 5 + (y > 60))])
    for x, y in polygon((50, 51), (55, 51), (56, 57), (52, 69), (49, 57)) - head:
        c.put(x, y, S['red'][0 if x < 51 else 1 if x < 54 else 2])
    for x, y in head:
        t = tone(bits, x, y, 2)
        hair = y < 19 - abs(x - 50) / 12 or (x < 41 and y < 28) or (x > 60 and y < 34 and t > .4)
        n = sum(bits[y + j][x + i] for i, j in ((1, 0), (-1, 0), (0, 1), (0, -1)))
        if hair:
            v = 2 + t * 4 + (x - 44) / 12 - (y < 12) * 1.5
            c.put(x, y, S['brown'][max(0, min(7, int(v)))])
        elif bits[y][x] and n >= 2 and y < 45:
            c.put(x, y, S['brown'][5])
        else:
            v = 2 + t * 7 + (x - 46) / 9 + (y > 42) * 1.5
            c.put(x, y, S['flesh'][max(0, min(10, int(v)))])
    sheet_ = {(x, y) for x, y in rect(41, 72, 63, 107) if k[y][x] == 7 or (k[y][x] == 2 and x < 52)}
    c.slope(sheet_, S['paper'], 1, .4)
    for x, y in rect(41, 74, 63, 90):           # writing on it
        if (x, y) in sheet_ and 44 < x < 60 and y % 3 == 0 and (x * 5 + y) % 7 > 1:
            c.put(x, y, S['shirt'][5])
    hand = polygon((37, 93), (42, 92), (50, 94), (51, 100), (48, 105), (41, 104), (37, 102))
    for x, y in hand:
        v = 2 + (x - 37) / 5 + (3 if k[y][x] == 2 and x > 41 else 0)
        c.put(x, y, S['flesh'][max(0, min(10, int(v)))])

    # the man at the right
    back = flood(dark, 180, 20, rect(170, 0, 255, 95)) | flood(dark, 250, 20, rect(170, 0, 255, 95))
    man = {p for p in rect(171, 10, 243, 95) - back}
    low = {(x, y) for x, y in rect(171, 96, 243, 106) if k[y][x] == 5 or 174 + (y - 96) * 2.5 < x < 236 - (y - 96) * 3}
    head = {p for p in polygon((192, 14), (199, 10), (213, 10), (219, 17), (220, 32), (216, 43), (207, 50), (200, 49), (193, 41), (190, 30), (190, 20))}
    body = body_rows(dark, 171, 243, 45, 95) | low
    suit(c, bits, body - head, S['tweed'], 190)
    for x, y in polygon((196, 44), (214, 44), (218, 48), (204, 71), (190, 48)) - head:
        c.put(x, y, S['cloth'][min(5, max(0, (x - 194) // 5 + (y > 60)))])
    for x, y in polygon((203, 53), (208, 53), (209, 58), (205, 71), (202, 60)):
        c.put(x, y, S['blue'][0 if x < 204 else 1 if x < 207 else 2])
    for x, y in head:
        t = tone(bits, x, y, 2)
        n = sum(bits[y + j][x + i] for i, j in ((1, 0), (-1, 0), (0, 1), (0, -1)))
        hair = y < 17 + (2 if x < 205 else 0) or (x < 194 and y < 31) or (x > 215 and y < 33)
        if hair:
            v = 1 + t * 7 + (x - 196) / 14
            c.put(x, y, S['silver'][max(0, min(6, int(v)))])
        elif bits[y][x] and n >= 2:
            c.put(x, y, S['brown'][3 if 27 < y < 43 else 1])
        else:
            v = 1 + t * 6 + (x - 198) / 8 + (y > 43)
            c.put(x, y, S['flesh'][max(0, min(9, int(v)))])
    for x, y in polygon((199, 40), (208, 40), (208, 42), (199, 42)):
        if bits[y][x]:
            c.put(x, y, S['lips'][1])
    hands = {(x, y) for x, y in rect(193, 91, 218, 106) if k[y][x] in (5, 2) and flood_hand(x, y)}
    for x, y in hands:
        v = 2 + (x - 193) / 8 + (y - 91) / 6 + (3 if k[y][x] == 2 else 0)
        c.put(x, y, S['flesh'][max(0, min(10, int(v)))])
    for i in range(12):                          # the pen
        c.put(199 + i // 2, 84 + i, S['blue'][2])
        c.put(200 + i // 2, 84 + i, S['blue'][0])
    # the sheet on the desk
    page = {(x, y) for x, y in rect(130, 101, 183, 125) if k[y][x] == 7}
    c.slope(page, S['paper'], 1, 2)
    for y in range(101, 126):
        xs = [x for x in range(130, 184) if k[y][x] == 7]
        for x in range(min(xs, default=0), max(xs, default=-1)):
            if (x, y) not in page:
                c.put(x, y, S['blue'][1])
    for x, y in sorted(page):
        if (x, y + 1) not in page and k[y + 1][x] == 2 and y > 112:
            c.put(x, y + 1, S['desk'][11])
    im = c.save('scene/studio', C, S)
    sheet('studio', [(black_white(bits), im)], 4, across=1)


def flood_hand(x, y):
    return (194 <= x <= 206 and 93 <= y <= 105) or (203 <= x <= 217 and 91 <= y <= 101 and x + y > 298)


# --- the pitch --------------------------------------------------------------------------------------------

def pitch(turned):
    bits = source.pitch()
    dice = random.Random(3)
    if turned:
        bits = [r[::-1] for r in bits[::-1]]
    c = Canvas(256, 176, 0)
    goal = 155 if turned else 20                # the first or last line of play
    for x, y in rect(0, 0, 255, 175):
        out = y > 158 if turned else y < 17
        stripe = P['edge'] if out else P['light'] if x // 16 % 2 else P['dark']
        n = dice.randrange(24)
        v = 3 + (n == 0) * 2 - (n == 5) * 2 + (n % 5 == 1) * .7 + (x % 16) / 16
        c.put(x, y, stripe[max(0, min(7, int(v)))])
    # the ground is worn before the goal
    gy = 150 if turned else 25
    for x, y in rect(90, 0, 166, 175):
        d = math.hypot((x - 131) / 26, (y - gy) / 7)
        if d < 1 and dice.random() > d * d:
            if (y < goal - 2) if turned else (y > 18):
                c.put(x, y, P['mud'][min(5, dice.randrange(3) + int(d * 3))])
    net = rect(106, 0, 150, 16) if not turned else rect(105, 159, 149, 175)
    for x, y in net:                            # behind the net it is dark
        if any(bits[y][i] for i in range(100, x + 1)) and any(bits[y][i] for i in range(x, 156)):
            c.put(x, y, P['edge'][6])
    for x, y in ink(bits, rect(0, 0, 255, 175)):
        if (x, y) in net:
            c.put(x, y, P['net'][(x + y) % 3 + 1])
        else:
            c.put(x, y, P['line'][(x * 7 + y * 3) % 5 // 2])
    # posts and bar
    row = 4 if not turned else 171
    xs = [x for x in range(256) if bits[row][x]]
    for y in range(4, 17) if not turned else range(159, 172):
        for x in (min(xs), max(xs)):
            c.put(x, y, P['net'][0])
    for x in range(min(xs), max(xs) + 1):
        if bits[row][x]:
            c.put(x, row, P['net'][0])
    name = 'scene/pitch' + ('2' if turned else '')
    im = c.save(name, C, P)
    sheet(name[6:], [(black_white(bits), im)], 3, across=1)


if __name__ == '__main__':
    what = sys.argv[1:] or ['office', 'studio', 'pitch']
    if 'office' in what:
        office_parts(office())
    if 'studio' in what:
        studio()
    if 'pitch' in what:
        pitch(0)
        pitch(1)
