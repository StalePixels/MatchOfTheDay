#!/usr/bin/env python3
"""Looks for parts of the original in files.

Every 24 bytes of the original that are not almost all the same are searched, in the
bytes of the file as they are.

  usage: clean.py FILE ...
"""
import pathlib
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1] / 'tools' / 'map'))
import disk  # noqa: E402

N = 24


def main():
    d, seen = disk.image(), set()
    for run in disk.files(d).values():
        b = bytes(d[p] for p in run)
        for i in range(len(b) - N):
            p = b[i:i + N]
            if len(set(p)) > 6:
                seen.add(p)
    bad = 0
    for name in sys.argv[1:]:
        b = pathlib.Path(name).read_bytes()
        hits = [i for i in range(len(b) - N) if b[i:i + N] in seen]
        print('%s: %s' % (name, 'nothing of the original' if not hits else 'FOUND at %s' % hits[:8]))
        bad += bool(hits)
    sys.exit(bad)


if __name__ == '__main__':
    main()
