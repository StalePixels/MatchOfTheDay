#!/usr/bin/env python3
"""Paints the icons, the faces, the pointers, the marks and the players.

  usage: tools/art/small.py            needs Pillow. The sheets are in build/sheets
"""
import source
from canvas import Canvas, black_white, flood, ink, rect, sheet
from palette import COMMON as C, ICONS as I, KIT as K, STUDIO as S, TRANSPARENT

NAMES = 'empty selection physio transfers trainer scout matches cash table fixtures save highlights match news'.split()


def icon_colour(n, x, y, bit, a):
    """The ramp for a pixel, and how dark it starts."""
    name = NAMES[n]
    if name == 'empty':
        return 'paper' if not bit else 'grey', 0
    if name == 'selection':
        return ('green', 2) if bit else ('blue', 0)
    if name == 'physio':
        if not bit:
            return 'red', 2
        if x >= 18 and y >= 15:
            return 'gold', 0
        return ('steel', 1) if x + y > 34 or (x < 13 and y > 20) else ('paper', 0)
    if name == 'transfers':
        if a & 7 == 6 or a >> 3 & 7 == 6:
            if x < 5 or x > 27:
                return ('gold', 2) if bit else ('blue', 3)
            return ('flesh', 0) if bit else ('flesh', 5)
        return ('paper', 0) if bit else ('blue', 3)
    if name == 'trainer':
        if y >= 24:
            return ('cyan', 0) if bit else ('navy', 0)
        return ('leather', 1) if not bit else ('green', 1)
    return None


def icon(n):
    bits = source.grid(source.data('icon/' + NAMES[n]), 4)
    at = source.data('icon_colours/%d' % n)
    name = NAMES[n]
    c = Canvas(32, 32)
    plain = {0: 'grey', 1: 'blue', 2: 'red', 3: 'red', 4: 'green', 5: 'cyan', 6: 'gold', 7: 'paper'}
    back = flood(bits, 5, 20) | flood(bits, 26, 20)
    for y in range(32):
        for x in range(32):
            a, bit = at[y // 8 * 4 + x // 8], bits[y][x]
            got = icon_colour(n, x, y, bit, a)
            if got is None:
                k = a & 7 if bit else a >> 3 & 7
                got = plain[k], 1 if k else 5
                if name == 'scout' and k == 4:
                    got = ('green', 0) if (x // 4) % 2 else ('green', 1)
                if name == 'scout' and k == 0:
                    got = ('leather', 3) if 12 <= x <= 20 and y > 16 else ('navy', 3)
                if name == 'scout' and k == 5:
                    got = 'cyan', 1
                if name == 'cash':
                    got = ('steel', 1) if bit else ('navy', 2)
                    if 10 <= x <= 21 and 4 <= y <= 7:
                        got = ('lime', 0) if not bit else ('grey', 5)
                    if not bit and y > 9 and 10 <= x <= 21:
                        got = 'navy', 3
                if name == 'table':
                    got = ('green', 5) if not bit else ('lime', 0)
                    if y < 9 and bit:
                        got = 'gold', 0
                if name == 'fixtures':
                    got = ('navy', 0) if k == 0 else ('cyan', 0)
                if name == 'save':
                    got = ('paper', 0) if bit else ('blue', 3)
                    if bit and 6 <= x <= 26 and 10 <= y <= 19:
                        got = 'gold', 1
                    if y > 19 and bit:
                        got = 'steel', 1
                if name == 'highlights':
                    got = ('steel', 1) if bit else ('green', 2)
                    if bit and y > 14:
                        got = 'steel', 3
                if name == 'match':
                    got = ('gold', 0) if bit else ('navy', 0)
                if name == 'news':
                    got = {1: ('blue', 2), 6: ('flesh', 0), 7: ('paper', 0), 2: ('red', 1)}.get(k, ('navy', 3))
                    if k == 1 and (x, y) not in back:
                        got = 'leather', 3
            r = I[got[0]]
            v = got[1] + y / 10
            same = lambda i, j: 0 <= i < 32 and 0 <= j < 32 and bits[j][i] == bit
            if not same(x, y - 1) or not same(x - 1, y):
                v -= 1
            if not same(x, y + 1) or not same(x + 1, y):
                v += 1
            c.put(x, y, r[max(0, min(len(r) - 1, int(v + .5)))])
    # the frame: a bevel all round
    f = {'empty': 'paper', 'match': 'gold', 'save': 'blue', 'news': 'blue', 'physio': 'red', 'transfers': 'blue', 'cash': 'steel'}.get(name, 'steel')
    for i in range(32):
        for k, (light, dark) in enumerate(((1, 6), (3, 4))):
            if k <= i < 32 - k:
                c.put(i, k, I[f][light])
                c.put(k, i, I[f][light])
                c.put(i, 31 - k, I[f][dark])
                c.put(31 - k, i, I[f][dark])
    if name == 'empty':
        c.fill(rect(2, 2, 29, 29), I['paper'][1])
        for i in range(2, 30):
            c.put(i, 2, I['paper'][4])
            c.put(2, i, I['paper'][4])
    c.save('icon/' + name, C, I)
    return black_white(bits), c.save('icon/' + name, C, I)


# --- faces: layers of 40 pixels. Outside the head they are transparent ------------------

def spans(bits):
    """The first and last ink of each row."""
    return [([x for x in range(40) if r[x]] or [20])[0::max(1, sum(r) - 1)][:2] if sum(r) > 1 else None for r in bits]


def skin(x, a, b, extra=0):
    """The light comes from the left."""
    s = C['skin']
    t = (x - a) / max(1, b - a)
    v = (1.5 if t < .12 else 0 if t < .45 else 1 if t < .62 else 2 if t < .78 else 3 if t < .92 else 4) + extra
    return s[min(6, int(v))]


def hair():
    bits = source.grid(source.data('face/hair'), 5)
    c = Canvas(40, 102)
    h = C['hair']
    for f in range(6):
        rows = bits[17 * f:17 * f + 17]
        for y, r in enumerate(rows):
            xs = [x for x in range(40) if r[x]]
            if not xs:
                continue
            a, b = xs[0], xs[-1]
            for x in range(a, b + 1):
                if not r[x]:
                    # the brow, or the bald head
                    c.put(x, 17 * f + y, skin(x, a, b, 0 if y > 6 else -1 if y > 3 else 0))
                    continue
                up = y == 0 or not rows[y - 1][x]
                v = 3 + (x - 20) / 9 + y / 9
                if up:
                    v = 1 + (x - 12) / 14
                elif (x * 3 + y) % 7 == 0:
                    v -= 1.4
                if f == 4 and len(xs) < 10:
                    v = 4 + (x > 20)
                c.put(x, 17 * f + y, h[max(0, min(7, int(v)))])
    return black_white(bits), c.save('face/hair', C)


def eyes():
    bits = source.grid(source.data('face/eyes'), 5)
    c = Canvas(40, 49)
    for f in range(7):
        rows = bits[7 * f:7 * f + 7]
        for y, r in enumerate(rows):
            xs = [x for x in range(40) if r[x]]
            a, b = (xs[0], xs[-1]) if xs else (6, 33)
            a, b = min(a, 8), max(b, 31)
            for x in range(a, b + 1):
                v = skin(x, a, b)
                edge = x - a < 3 or b - x < 3
                if r[x]:
                    v = C['skin'][6] if edge else C['hair'][6]
                    if f >= 4 and not edge:
                        v = C['steel'][0]
                elif not edge and y in (2, 3, 4) and f in (0, 1, 4) and any(r[x - k] for k in (1, 2)) and any(r[x + k] for k in (1, 2)):
                    v = C['white'][0]
                c.put(x, 7 * f + y, v)
    return black_white(bits), c.save('face/eyes', C)


def chin():
    bits = source.grid(source.data('face/chin'), 5)
    c = Canvas(40, 64)
    for f in range(4):
        rows = bits[16 * f:16 * f + 16]
        # the neck and shoulders are ink that is wide
        for y, r in enumerate(rows):
            xs = [x for x in range(40) if r[x]]
            if not xs:
                continue
            left = [x for x in xs if x < 20]
            right = [x for x in xs if x >= 20]
            a = max(left) if left else 19
            b = min(right) if right else 20
            for x in range(40):
                yy = 16 * f + y
                if a < x < b:
                    c.put(x, yy, skin(x, a, b, y / 12))
                elif r[x]:
                    solid = sum(r[max(0, x - 2):x + 3]) >= 4
                    if solid and y > 9:
                        v = (y - 8) / 2 + (x > 20) * 1.5
                        c.put(x, yy, C['ink_dark'][min(7, int(v))] if x not in (a, b) else C['ink_grey'][5])
                    else:
                        c.put(x, yy, C['skin'][6 if x < 20 else 7])
    return black_white(bits), c.save('face/chin', C)


def nose_mouth():
    out = []
    bits = source.grid(source.data('face/nose'), 1)
    c = Canvas(8, 16)
    for y in range(16):
        for x in range(8):
            if bits[y][x]:
                c.put(x, y, C['skin'][5])
    out.append((black_white(bits), c.save('face/nose', C)))
    bits = source.grid(source.data('face/mouth'), 1)
    c = Canvas(8, 12)
    for y in range(12):
        for x in range(8):
            c.put(x, y, C['ink_red'][6] if bits[y][x] else C['skin'][1])
            if bits[y][x] and y % 3 == 1:
                c.put(x, y, C['hair'][5])
    out.append((black_white(bits), c.save('face/mouth', C)))
    return out


# --- the pointers ---------------------------------------------------------------------------

def pointer(n):
    b = source.data('pointer/%d' % n)
    mask = source.grid(b''.join(b[4 * y:4 * y + 2] for y in range(16)), 2)
    bits = source.grid(b''.join(b[4 * y + 2:4 * y + 4] for y in range(16)), 2)
    c = Canvas(32, 16)
    for y in range(16):
        for x in range(16):
            if bits[y][x]:
                v = C['ink_white'][min(7, y // 3)] if n == 0 or y < 8 else C['ink_yellow'][min(7, y - 8)]
            elif not mask[y][x]:
                v = C['shade'][0]
            else:
                continue
            c.put(x + 16, y, v)
    return black_white(bits), c.save('pointer/p%d' % n, C)


def marks():
    out = []
    for name in ('cross', 'ball'):
        bits = source.grid(source.data('icon/' + name), 1)
        c = Canvas(8, 8)
        for y in range(8):
            for x in range(8):
                if name == 'cross':
                    c.put(x, y, C['ink_white'][y] if bits[y][x] else C['ink_red'][min(7, 1 + y // 2)])
                    if bits[y][x] and (x in (0, 7) and y in (0, 7)):
                        c.put(x, y, TRANSPARENT)
                else:
                    v = C['ink_white'][y] if bits[y][x] else C['shade'][0]
                    if not bits[y][x] and (x in (0, 7) or y in (0, 7)) and not (2 <= x <= 5 or 2 <= y <= 5):
                        v = TRANSPARENT
                    c.put(x, y, v)
        out.append((black_white(bits), c.save('mark/' + name, C)))
    return out


# --- players ------------------------------------------------------------------------------------------

def player(n):
    bits = source.grid(source.data('player/way%d' % n), 2)
    k = K['other']
    c = Canvas(16, 20)
    for f in range(2):
        rows = bits[10 * f:10 * f + 10]
        pts = [(x, y) for y in range(10) for x in range(16) if rows[y][x]]
        x0, x1 = min(p[0] for p in pts), max(p[0] for p in pts)
        y0, y1 = min(p[1] for p in pts), max(p[1] for p in pts)
        # what has the outline on all four sides is hair
        on = lambda q: any(0 <= i < 16 and 0 <= j < 10 and rows[j][i] for i, j in q)
        head = {(x, y) for y in range(10) for x in range(16) if not rows[y][x]
                and on([(i, y) for i in range(x)]) and on([(i, y) for i in range(x + 1, 16)])
                and on([(x, j) for j in range(y)]) and on([(x, j) for j in range(y + 1, 10)])}
        mx = sum(x for x, y in head) / len(head)
        my = sum(y for x, y in head) / len(head)
        for x, y in pts:
            v = (y - y0) * 3 // max(1, y1 - y0) + (x > (x0 + x1) / 2)
            far = (x - mx) ** 2 + (y - my) ** 2 > 12
            c.put(x, 10 * f + y, k[6 + (x > (x0 + x1) / 2)] if far else k[min(5, v)])
        for x, y in head:
            c.put(x, 10 * f + y, k[8] if (x + y) % 3 else k[7])
    return black_white(bits), c.save('player/way%d' % n, K)


def ball():
    bits = source.grid(source.data('player/ball'), 2)
    c = Canvas(16, 10)
    k = K['keeper']
    pts = sorted(ink(bits, rect(0, 0, 15, 9)))
    top = min(y for x, y in pts)
    for x, y in pts:
        c.put(x, y, k[10 if y - top < 3 else 11])
    return black_white(bits), c.save('player/ball', K)


def lips():
    """The mouths in the studio."""
    out = []
    for name, hair_over in (('host', 1), ('guest', 0)):
        bits = source.grid(source.data('face/%s_mouth' % name), 1)
        c = Canvas(8, 12)
        for y in range(12):
            for x in range(8):
                if bits[y][x]:
                    v = S['lips'][1 if y % 4 else 0]
                    if hair_over and y % 4 == 0:
                        v = S['brown'][3]
                else:
                    v = S['flesh'][3 + x // 3]
                c.put(x, y, v)
        out.append((black_white(bits), c.save('talk/' + name, C, S)))
    return out


if __name__ == '__main__':
    sheet('icons', [icon(n) for n in range(14)], 5, across=4)
    sheet('faces', [hair(), eyes(), chin()] + nose_mouth(), 5, across=3)
    sheet('pointers', [pointer(n) for n in range(8)] + marks(), 6, across=4)
    sheet('players', [player(n) for n in range(8)] + [ball()] + lips(), 8, back=(30, 140, 30), across=4)
