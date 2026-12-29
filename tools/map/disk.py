"""The files of the original disk, with the place in the image of every byte.

It has a +3DOS file system: one reserved track, blocks of 1K, and a header of
128 bytes before the data of each file.
"""
import pathlib

ROOT = pathlib.Path(__file__).resolve().parents[2]
NAME = 'Match Of The Day Tape Master Disk - Side A.dsk'
TRACK = 4608


def image():
    return (ROOT / 'original' / NAME).read_bytes()


def sectors(d):
    """The place in the image of each byte of the disk, in the order of the sectors."""
    if d[:8] != b'EXTENDED':
        raise SystemExit('not an extended DSK image')
    place, at = [], 256
    for i in range(d[0x30] * d[0x31]):
        size = d[0x34 + i] * 256
        if not size:
            continue
        found, p = [], at + 256
        for k in range(d[at + 0x15]):
            h = d[at + 0x18 + 8 * k: at + 0x20 + 8 * k]
            length = h[6] + 256 * h[7]
            found.append((h[2], p, length))
            p += length
        for _, p, length in sorted(found):
            place.extend(range(p, p + length))
        at += size
    return place


def files(d=None):
    """{name: [place of each byte of the data]}, without the +3DOS header."""
    d = d or image()
    place = sectors(d)
    out = {}
    for e in range(TRACK, TRACK + 2048, 32):
        entry = bytes(d[place[e + i]] for i in range(32))
        if entry[0] > 15:
            continue
        name = bytes(c & 127 for c in entry[1:12]).decode()
        name = (name[:8].strip() + '.' + name[8:].strip()).strip('.')
        run = []
        for b in entry[16:]:
            if b:
                run += place[TRACK + b * 1024: TRACK + b * 1024 + 1024]
        out.setdefault(name, {})[entry[12]] = run[:entry[15] * 128]
    result = {}
    for name, parts in out.items():
        run = [p for k in sorted(parts) for p in parts[k]]
        head = bytes(d[p] for p in run[:128])
        assert head[:8] == b'PLUS3DOS'
        length = head[16] + 256 * head[17]
        result[name] = run[128:128 + length]
    return result


def pieces(run):
    """A list of places as [offset, length] pieces."""
    out = []
    for p in run:
        if out and out[-1][0] + out[-1][1] == p:
            out[-1][1] += 1
        else:
            out.append([p, 1])
    return out
