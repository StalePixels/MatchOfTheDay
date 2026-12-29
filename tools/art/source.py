"""The original's pictures for the programs that paint, from the player's file."""
import json
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools' / 'map'))
import disk  # noqa: E402

_image = disk.image()
_items = {i['id']: i for i in json.loads((ROOT / 'tools' / 'map' / 'map.json').read_text())}


def data(name):
    return b''.join(_image[p['offset']:p['offset'] + p['length']] for p in _items[name]['pieces'])


def grid(b, wide):
    """Rows of 0 and 1 from bytes of 8 pixels."""
    return [[b[y + x // 8] >> (7 - x % 8) & 1 for x in range(wide * 8)] for y in range(0, len(b), wide)]


def unpack(b):
    out, i = bytearray(), 0
    while True:
        v = b[i]
        i += 1
        if v:
            out.append(v)
            continue
        n = b[i]
        i += 1
        if not n:
            return bytes(out)
        out += bytes(n)


def screen(b, rows):
    """Rows of pixels from bytes in the order of the screen."""
    return grid(b''.join(b[(y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2:][:32] for y in range(rows)), 32)


def scene(name):
    """A packed scene: its pixels, and ink and paper of each cell of 8 x 8."""
    return screen(unpack(data(name)), 128), data(name + '_colours')


def loading():
    b = data('loading/screen')
    return screen(b, 192), b[6144:]


def pitch():
    tiles, plan = data('pitch/tiles'), data('pitch/map')
    rows = []
    for y in range(176):
        rows.append(b''.join(tiles[plan[y // 16 * 16 + i] * 32 + (y % 16) * 2:][:2] for i in range(16)))
    return grid(b''.join(rows), 32)
