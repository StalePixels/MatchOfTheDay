#!/usr/bin/env python3
"""Decodes every item of map.json from the original, into build/map/items.

It stops when an item is outside the file, when two items share a byte, when a
pointer leads to something that is not an item, or when a stream does not end
where its item ends. Then it lists the bytes of the file that are in no item: those of the disk's sectors, and with -v also
the headers of the image.

  usage: tools/map/check.py [-v]            needs Pillow
"""
import json
import pathlib
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import disk  # noqa: E402
from PIL import Image  # noqa: E402

OUT = disk.ROOT / 'build' / 'map' / 'items'


def fail(item, why):
    sys.exit('%s: %s' % (item['id'], why))


def unpack(data, size, item):
    """0 and a count is a run of zeros; 0 and 0 is the end."""
    out, i = bytearray(), 0
    while True:
        b = data[i]
        i += 1
        if b:
            out.append(b)
            continue
        n = data[i]
        i += 1
        if not n:
            break
        out += bytes(n)
    if i != len(data) or len(out) != size:
        fail(item, 'the packed picture ends at %d of %d with %d bytes' % (i, len(data), len(out)))
    return bytes(out)


def screen_rows(data, rows):
    return b''.join(data[(y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2:][:32] for y in range(rows))


def bits(data, wide):
    """An image of rows of `wide` bytes, a set bit is white."""
    im = Image.new('L', (wide * 8, len(data) // wide))
    im.putdata([255 if b >> (7 - k) & 1 else 0 for b in data for k in range(8)])
    return im


def text(data, item):
    """[(x, y, text)]: a count first, then the letters; 0 x y is a place."""
    out, i, n = [(0, 0, '')], 1, data[0] or 256
    while n and i < len(data) and data[i] != 255:
        if data[i] == 0:
            out.append((data[i + 1], data[i + 2], ''))
            i += 3
            continue
        x, y, t = out[-1]
        out[-1] = x, y, t + chr(data[i])
        i, n = i + 1, n - 1
    if i < len(data) and data[i] == 255:
        i += 1
    if i != len(data):
        fail(item, 'the text ends at %d of %d' % (i, len(data)))
    return [t for t in out if t[2]]


def script(data, i, item):
    """One man of a scene: x, y and his first run of 4 bytes, then the others.

    With no end mark, the man stands still where he is."""
    if data[i] == 255:
        return i + 1
    i += 6
    while i < len(data) and data[i] == 0xFE:
        i += 5
    return i + (data[i] in (0xFC, 0xFB)) if i < len(data) else i


def main():
    d = disk.image()
    items = json.loads((pathlib.Path(__file__).parent / 'map.json').read_text())
    owner = [None] * len(d)
    data, at = {}, {}
    for it in items:
        b = bytearray()
        for p in it['pieces']:
            o, n = p['offset'], p['length']
            if o < 0 or n < 1 or o + n > len(d):
                fail(it, 'outside the file')
            for k in range(o, o + n):
                if owner[k]:
                    fail(it, 'shares a byte with ' + owner[k])
                owner[k] = it['id']
            b += d[o:o + n]
        data[it['id']] = bytes(b)
        if 'address' in it:
            high = it['id'].startswith(('scene/studio', 'pitch/', 'player/', 'talk/', 'scene_scripts/')) or 'mouth' in it['id']
            at[it['id']] = int(it['address'], 16)

    OUT.mkdir(parents=True, exist_ok=True)
    for it in items:
        b, k, name = data[it['id']], it['kind'], it['id'].replace('/', '-')
        if it.get('record') and len(b) % it['record'] and 'budgets' not in it['id']:
            fail(it, 'not a whole number of records')
        if k == 'packed':
            bits(screen_rows(unpack(b, 4096, it), 128), 32).save(OUT / (name + '.png'))
        elif k == 'screen':
            bits(screen_rows(b, 192), 32).save(OUT / (name + '.png'))
        elif k in ('bitmap', 'frames', 'font', 'bitmap2'):
            w = it['width_bytes']
            if it.get('columns'):
                n, h = it['count'], it['height']
                b = b''.join(bytes((b[f * 2 * h + y], b[f * 2 * h + h + y])) for f in range(n) for y in range(h))
            if it.get('masked') == 2:
                rows = [b[i:i + 2 * w] for i in range(0, len(b), 2 * w)]
                b = b''.join(r[:w] for r in rows) + b''.join(r[w:] for r in rows)
            if len(b) % w or len(b) // w != it['height'] * it.get('count', 1) * (2 if it.get('masked') else 1):
                fail(it, 'has the wrong size')
            bits(b, w).save(OUT / (name + '.png'))
        elif k == 'text' and not it.get('raw'):
            if it['id'] != 'text/accept_small':
                text(b, it)
            (OUT / (name + '.txt')).write_text('\n'.join('%d,%d %s' % t for t in text(b, it)) if it['id'] != 'text/accept_small' else '')

    # the pointers
    index, body = data['scene_scripts/index'], data['scene_scripts/scripts']
    first, starts, end = at['scene_scripts/scripts'], set(), 0
    for i in range(0, len(index), 2):
        starts.add((index[i] | index[i + 1] << 8) - first)
    for s in sorted(starts):
        while end < s and body[end] == 255:     # a spare mark
            end += 1
        if s != end:
            sys.exit('scene_scripts: a script starts at %d and the last one ended at %d' % (s, end))
        end = script(body, s, {'id': 'scene_scripts/scripts'})
    if body[end:].strip(b'\xff'):
        sys.exit('scene_scripts: %d bytes after the last script' % (len(body) - end))
    for table, kind in (('table/comments', 'talk/'), ('table/rounds', 'talk/'), ('table/cup_titles', 'text/')):
        t = data[table]
        known = {a for n, a in at.items() if n.startswith(kind)}
        for i in range(0, len(t), 2):
            if (t[i] | t[i + 1] << 8) not in known:
                sys.exit('%s: entry %d leads to no item' % (table, i // 2))
    rounds = data['table/fixtures']
    for r in range(19):
        if sorted(rounds[20 * r:20 * r + 20]) != list(range(1, 21)):
            sys.exit('table/fixtures: round %d does not have each team once' % r)

    print('%d items, no error' % len(items))
    known, i = {'sectors': set(disk.sectors(d))}, 0
    while i < len(d):
        if owner[i]:
            i += 1
            continue
        j = i
        while j < len(d) and not owner[j] and (j in known['sectors']) == (i in known['sectors']):
            j += 1
        blank = len(set(d[i:j])) == 1
        if i in known['sectors'] or '-v' in sys.argv:
            print('%6d:%-6d %s%s' % (i, j - i, 'data' if i in known['sectors'] else 'headers', ', all %02x' % d[i] if blank else ''))
        i = j


if __name__ == '__main__':
    main()
