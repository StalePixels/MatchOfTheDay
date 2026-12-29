#!/usr/bin/env python3
"""The masks of the scenes that gfx/pictures.json cannot describe: the office and the
studio, which the original has packed, and the pitch, which it makes from tiles.

A mask is a byte for each pixel: the index of our picture XOR the original's pixel, 0
or 255. Alone it shows nothing. The game makes the original's pixels from the player's
file, and puts the mask over them.

  usage: tools/scenes.py make        the masks of art/scene/*.png, in gfx/scenes/
         tools/scenes.py png         the PNGs again, from the masks and the original
         tools/scenes.py check       compares them
         tools/scenes.py pack FILE   the masks in one file, for the NEX

pack needs nothing. The others need the original and Pillow.
"""
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
MASKS = ROOT / 'gfx' / 'scenes'
NAMES = ['office', 'studio', 'pitch', 'pitch2']         # in the order of the pages
SIZES = {'office': 256 * 128, 'studio': 256 * 128, 'pitch': 256 * 176, 'pitch2': 256 * 176}


def plain(name):
    sys.path.insert(0, str(ROOT / 'tools' / 'art'))
    import source
    if name.startswith('pitch'):
        rows = source.pitch()
        if name == 'pitch2':
            rows = [r[::-1] for r in rows[::-1]]
    else:
        rows = source.scene('scene/' + name)[0]
    return bytes(255 * v for r in rows for v in r)


def over(a, b):
    return bytes(x ^ y for x, y in zip(a, b))


def main():
    what = sys.argv[1] if len(sys.argv) > 1 else ''
    if what == 'pack' and len(sys.argv) == 3:
        out = b''
        for n in NAMES:
            m = (MASKS / (n + '.msk')).read_bytes()
            if len(m) != SIZES[n]:
                sys.exit('%s.msk has the wrong size' % n)
            out += m
        pathlib.Path(sys.argv[2]).write_bytes(out)
        return
    if what not in ('make', 'png', 'check'):
        sys.exit(__doc__)
    from PIL import Image
    MASKS.mkdir(exist_ok=True)
    for n in NAMES:
        art, mask = ROOT / 'art' / 'scene' / (n + '.png'), MASKS / (n + '.msk')
        if what == 'png':
            sys.path.insert(0, str(ROOT / 'tools' / 'art'))
            import palette
            im = Image.new('P', (256, SIZES[n] // 256))
            im.putpalette(palette.full(palette.COMMON, {'office': palette.OFFICE, 'studio': palette.STUDIO}.get(n, palette.PITCH)))
            im.putdata(over(mask.read_bytes(), plain(n)))
            art.parent.mkdir(parents=True, exist_ok=True)
            im.save(art)
            continue
        im = Image.open(art)
        b = im.tobytes()
        if im.mode != 'P' or len(b) != SIZES[n]:
            sys.exit('%s: not an 8-bit palette PNG of the right size' % art)
        if 227 in b:
            sys.exit('%s: has the transparent index 227' % art)
        if what == 'make':
            mask.write_bytes(over(b, plain(n)))
        elif over(mask.read_bytes(), plain(n)) != b:
            sys.exit('%s: is not what its mask gives' % art)
    print('%d scenes' % len(NAMES))


if __name__ == '__main__':
    main()
