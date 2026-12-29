#!/usr/bin/env python3
"""Writes gfx/pictures.json from map.json: the regions, the groups and the
pictures. It stops when the map and a region disagree about where a picture is.

  usage: tools/map/tables.py
"""
import json
import pathlib
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import disk  # noqa: E402

REGIONS = [('main', 'MOTD.BIN', 48, 0x5FB4), ('high', 'HIGH.BIN', 54, 0xC000)]
GROUPS = [('main', 'main', 56, 4, ['icon', 'pointer', 'face', 'picture', 'mark']), ('high', 'high', 60, 1, ['player', 'talk'])]
SETS = [('common', 0, 96), ('icons', 128, 96), ('kit', 96, 64), ('office', 96, 160), ('studio', 96, 160), ('pitch', 96, 160)]
# (id, id in the map, region, sets, changes)
PICTURES = [('icon/' + n, 'icon/' + n, 'main', ['icons'], {}) for n in
            'empty selection physio transfers trainer scout matches cash table fixtures save highlights match news'.split()]
# A pointer has its mask in the left half and its pixels in the right half.
PICTURES += [('pointer/p%d' % n, 'pointer/%d' % n, 'main', ['common'], {'width_bytes': 4}) for n in range(8)]
PICTURES += [('face/' + n, 'face/' + n, 'main', ['common'], {}) for n in ('hair', 'eyes', 'chin', 'nose', 'mouth')]
PICTURES += [('picture/toy', 'picture/toy', 'main', ['office'], {'width_bytes': 1, 'count': 6}),
             ('picture/screen', 'picture/screen', 'main', ['office'], {}),
             ('mark/cross', 'icon/cross', 'main', ['common'], {}), ('mark/ball', 'icon/ball', 'main', ['common'], {})]
PICTURES += [('player/way%d' % n, 'player/way%d' % n, 'high', ['kit'], {}) for n in range(8)]
PICTURES += [('player/ball', 'player/ball', 'high', ['kit'], {}),
             ('talk/guest', 'face/guest_mouth', 'high', ['studio'], {}), ('talk/host', 'face/host_mouth', 'high', ['studio'], {})]


def main():
    d = disk.image()
    files = disk.files(d)
    items = {i['id']: i for i in json.loads((pathlib.Path(__file__).parent / 'map.json').read_text())}
    out = {'regions': [], 'groups': [], 'sets': [], 'pictures': [], 'data': []}
    for name, f, page, first in REGIONS:
        out['regions'].append({'name': name, 'page': page, 'first': '0x%04X' % first,
                               'pieces': [{'file': 1, 'offset': o, 'length': n} for o, n in disk.pieces(files[f])]})
    for name, region, page, pages, pics in GROUPS:
        out['groups'].append({'name': name, 'region': region, 'page': page, 'pages': pages, 'pictures': pics})
    for name, first, count in SETS:
        out['sets'].append({'name': name, 'first': first, 'count': count})
    where = {r[0]: (files[r[1]], r[3]) for r in REGIONS}
    for id, src, region, sets, more in PICTURES:
        it = items[src]
        run, first = where[region]
        at, n = int(it['address'], 16), it['length']
        if disk.pieces(run[at - first:at - first + n]) != [[p['offset'], p['length']] for p in it['pieces']]:
            sys.exit('%s: the map and the region have other places for it' % id)
        p = {'id': id, 'region': region, 'address': it['address'], 'kind': 'font' if it.get('count', 1) > 1 else 'bitmap',
             'width_bytes': it['width_bytes'], 'height': it['height'], 'sets': sets}
        if it.get('count', 1) > 1:
            p['count'] = it['count']
        p.update(more)
        if p['width_bytes'] * p['height'] * p.get('count', 1) != n:
            sys.exit('%s: the size is wrong' % id)
        out['pictures'].append(p)
    text = '{\n' + ',\n'.join(' "%s": [\n%s\n ]' % (k, ',\n'.join('  ' + json.dumps(x) for x in v)) for k, v in out.items()) + '\n}\n'
    (disk.ROOT / 'gfx' / 'pictures.json').write_text(text)
    print('%d pictures' % len(out['pictures']))


if __name__ == '__main__':
    main()
