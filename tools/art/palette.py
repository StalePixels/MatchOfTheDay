"""The colours, and what each index is for. A colour is red, green, blue, 0 to 7.

COMMON is on every screen but the loading screen. The other sets follow it, and only
one of them is there at a time. KIT is for the sprites."""

TRANSPARENT = 227


def ramp(n, *stops):
    """n colours through the stops."""
    out = []
    for i in range(n):
        t = i * (len(stops) - 1) / (n - 1)
        k = min(int(t), len(stops) - 2)
        a, b = stops[k], stops[k + 1]
        out.append(tuple(int(a[c] + (b[c] - a[c]) * (t - k) + .5) for c in range(3)))
    return out


class Set:
    def __init__(self, first):
        self.first, self.next, self.colours, self.at = first, first, {}, {}

    def add(self, name, colours, at=None):
        if at is None:
            at = self.next
            if at <= TRANSPARENT < at + len(colours):
                at = TRANSPARENT + 1
        self.at[name] = list(range(at, at + len(colours)))
        for i, c in enumerate(colours):
            assert at + i not in self.colours and at + i != TRANSPARENT, (name, at + i)
            self.colours[at + i] = c
        self.next = max(self.next, at + len(colours))

    def __getitem__(self, name):
        return self.at[name]


COMMON = Set(0)
COMMON.add('black', [(0, 0, 0)])
COMMON.add('white', [(7, 7, 7)])
COMMON.add('shade', [(0, 0, 1)])
COMMON.add('red', [(7, 3, 2), (5, 0, 0), (2, 0, 0)])
COMMON.add('wood', [(2, 1, 1)])
COMMON.add('dark', [(1, 1, 2)])
COMMON.add('ink_white', ramp(8, (7, 7, 7), (7, 7, 7), (5, 5, 7)))
COMMON.add('ink_yellow', ramp(8, (7, 7, 4), (7, 6, 0), (7, 4, 0)))
COMMON.add('ink_cyan', ramp(8, (5, 7, 7), (1, 6, 7), (0, 4, 6)))
COMMON.add('ink_green', ramp(8, (5, 7, 4), (1, 7, 1), (0, 4, 0)))
COMMON.add('ink_red', ramp(8, (7, 4, 3), (7, 1, 1), (4, 0, 0)))
COMMON.add('ink_dark', ramp(8, (2, 1, 3), (0, 0, 1)))
COMMON.add('ink_grey', ramp(8, (6, 6, 6), (2, 2, 3)))
COMMON.add('skin', [(7, 6, 5), (7, 6, 4), (7, 5, 4), (7, 5, 3), (6, 4, 3), (5, 3, 2), (4, 2, 1), (2, 1, 1)])
COMMON.add('hair', [(5, 4, 2), (4, 3, 1), (4, 2, 1), (3, 2, 1), (2, 1, 0), (2, 1, 1), (1, 0, 0), (0, 0, 0)])
COMMON.add('ink_magenta', ramp(8, (7, 5, 7), (7, 1, 6), (4, 0, 4)))
COMMON.add('steel', [(1, 1, 2), (3, 3, 4), (5, 5, 6), (7, 7, 7), (5, 5, 6), (4, 4, 5), (2, 2, 3), (1, 1, 1)])

ICONS = Set(128)
ICONS.add('paper', ramp(8, (7, 7, 7), (6, 6, 5), (4, 4, 4)))
ICONS.add('blue', ramp(8, (4, 5, 7), (1, 2, 7), (0, 0, 2)))
ICONS.add('green', ramp(8, (4, 7, 3), (0, 5, 1), (0, 2, 0)))
ICONS.add('red', ramp(8, (7, 5, 4), (7, 1, 0), (3, 0, 0)))
ICONS.add('gold', ramp(8, (7, 7, 5), (7, 6, 1), (4, 2, 0)))
ICONS.add('cyan', ramp(8, (6, 7, 7), (1, 5, 7), (0, 2, 4)))
ICONS.add('grey', ramp(8, (6, 6, 6), (0, 0, 0)))
ICONS.add('leather', ramp(8, (6, 4, 2), (3, 1, 0), (1, 0, 0)))
ICONS.add('steel', ramp(8, (7, 7, 7), (4, 4, 5), (1, 1, 2)))
ICONS.add('flesh', ramp(8, (7, 6, 5), (6, 4, 3), (3, 1, 1)))
ICONS.add('navy', ramp(8, (1, 2, 5), (0, 1, 3), (0, 0, 1)))
ICONS.add('lime', ramp(8, (6, 7, 4), (3, 6, 1), (1, 3, 0)))

KIT = Set(96)
for _name, _light, _mid, _low in (('other', (7, 5, 7), (7, 1, 6), (4, 0, 4)), ('ours', (7, 7, 5), (7, 6, 0), (5, 3, 0)), ('keeper', (7, 7, 7), (6, 6, 7), (4, 4, 5))):
    # shirt, light to dark; skin; hair; boots; and what the ball needs
    KIT.add(_name, ramp(6, _light, _mid, _low) + [(7, 5, 4), (5, 3, 2), (2, 1, 0), (0, 0, 0), (7, 7, 7), (5, 5, 6), (3, 3, 4), (1, 1, 1), (0, 0, 0), (0, 0, 0)])
KIT.add('shade', [(0, 2, 0)] * 16)

OFFICE = Set(96)
OFFICE.add('wall', ramp(12, (7, 7, 5), (7, 6, 3), (5, 4, 2)))
OFFICE.add('wood', ramp(12, (6, 4, 2), (4, 2, 1), (1, 0, 0)))
OFFICE.add('carpet', ramp(8, (6, 1, 1), (2, 0, 1)))
OFFICE.add('desk', ramp(10, (3, 5, 3), (1, 3, 2), (0, 1, 1)))
OFFICE.add('sky', ramp(10, (1, 4, 7), (3, 6, 7), (6, 7, 7)))
OFFICE.add('phone', ramp(8, (5, 7, 7), (1, 5, 5), (0, 2, 2)))
OFFICE.add('beige', ramp(10, (7, 7, 6), (5, 5, 4), (2, 2, 2)))
OFFICE.add('suit', ramp(8, (3, 3, 5), (1, 1, 3), (0, 0, 1)))
OFFICE.add('silver', ramp(10, (7, 7, 7), (4, 5, 6), (1, 1, 3)))
OFFICE.add('gold', ramp(10, (7, 7, 5), (7, 5, 1), (3, 1, 0)))
OFFICE.add('frame', ramp(6, (7, 7, 7), (4, 4, 4)))
OFFICE.add('paper', ramp(5, (7, 7, 7), (5, 5, 5)))
OFFICE.add('glass', ramp(6, (6, 7, 7), (3, 4, 5)))
OFFICE.add('tube', [(0, 1, 0), (0, 2, 1), (0, 3, 1), (1, 7, 2)])
OFFICE.add('tie', [(7, 2, 1), (4, 0, 0)])
OFFICE.add('bush', ramp(8, (3, 6, 1), (1, 4, 1), (0, 1, 0)), at=232)
# the sun of the morning and of 11 o'clock: 3 bands each, as the sky behind it
OFFICE.add('sun', [OFFICE.colours[OFFICE['sky'][k]] for k in (4, 5, 6, 2, 3, 3)], at=240)
OFFICE.add('cursor', [(1, 7, 2), (0, 1, 0)], at=254)

STUDIO = Set(96)
STUDIO.add('back', ramp(16, (0, 1, 3), (0, 3, 6), (3, 6, 7)))
STUDIO.add('desk', ramp(12, (7, 3, 2), (6, 0, 0), (2, 0, 0)))
STUDIO.add('sign', ramp(8, (1, 2, 5), (0, 0, 1)))
STUDIO.add('gold', ramp(10, (7, 7, 6), (7, 6, 1), (6, 3, 0)))
STUDIO.add('steel', ramp(6, (7, 7, 7), (2, 2, 3)))
STUDIO.add('grey', ramp(12, (5, 5, 6), (3, 3, 4), (0, 0, 1)))
STUDIO.add('tweed', ramp(12, (6, 5, 3), (4, 3, 2), (1, 0, 0)))
STUDIO.add('shirt', ramp(6, (7, 7, 7), (4, 5, 6)))
STUDIO.add('cloth', ramp(6, (5, 7, 7), (3, 4, 6)))
STUDIO.add('flesh', ramp(12, (7, 7, 5), (7, 5, 3), (4, 2, 1)))
STUDIO.add('brown', ramp(8, (4, 3, 2), (0, 0, 0)))
STUDIO.add('silver', ramp(8, (7, 7, 7), (3, 3, 3)))
STUDIO.add('paper', ramp(6, (7, 7, 7), (5, 5, 5)))
STUDIO.add('red', [(7, 3, 2), (6, 0, 0), (3, 0, 0)])
STUDIO.add('blue', [(3, 4, 7), (1, 1, 5), (0, 0, 2)])
STUDIO.add('lips', [(5, 1, 1), (3, 0, 0), (1, 0, 0)])

PITCH = Set(96)
PITCH.add('light', ramp(8, (3, 7, 2), (1, 5, 1)))
PITCH.add('dark', ramp(8, (1, 5, 1), (0, 3, 0)))
PITCH.add('edge', ramp(8, (1, 4, 1), (0, 2, 0)))
PITCH.add('line', ramp(6, (7, 7, 7), (4, 6, 4)))
PITCH.add('net', ramp(6, (7, 7, 7), (3, 4, 4)))
PITCH.add('mud', ramp(6, (3, 5, 1), (2, 3, 1)))

LOADING = Set(0)
LOADING.add('black', [(0, 0, 0)])
LOADING.add('night', ramp(16, (0, 0, 1), (0, 1, 3), (1, 2, 5)))
LOADING.add('lamp', ramp(8, (7, 7, 7), (4, 5, 7), (1, 2, 4)))
LOADING.add('crowd', [(1, 1, 2), (2, 1, 3), (1, 2, 4), (3, 2, 3), (2, 2, 4), (0, 1, 2)])
LOADING.add('grass', ramp(16, (1, 4, 1), (1, 6, 1), (4, 7, 2)))
LOADING.add('stripe', ramp(16, (0, 3, 0), (0, 5, 1), (2, 6, 1)))
LOADING.add('gold', ramp(12, (7, 7, 6), (7, 6, 1), (6, 3, 0)))
LOADING.add('white', ramp(10, (7, 7, 7), (4, 4, 6)))
LOADING.add('skin', ramp(16, (7, 7, 5), (7, 5, 3), (3, 1, 1)))
LOADING.add('shirt', ramp(16, (5, 7, 7), (1, 5, 7), (0, 1, 3)))
LOADING.add('shorts', ramp(14, (7, 6, 7), (7, 1, 5), (2, 0, 2)))
LOADING.add('hair', ramp(8, (4, 3, 2), (0, 0, 0)))
LOADING.add('boot', ramp(8, (5, 5, 6), (0, 0, 0)))
LOADING.add('plate', ramp(8, (5, 7, 7), (1, 5, 6)))
LOADING.add('navy', ramp(6, (1, 1, 5), (0, 0, 1)))
LOADING.add('cyan', [(1, 7, 7)])
LOADING.add('red', [(7, 1, 1)])
LOADING.add('green', [(1, 7, 1)])
LOADING.add('shadow', ramp(4, (0, 3, 0), (0, 1, 0)))


def full(*sets):
    """256 colours for a PNG, as red, green, blue bytes."""
    out = [(0, 0, 0)] * 256
    for s in sets:
        for i, c in s.colours.items():
            out[i] = c
    out[TRANSPARENT] = (7, 0, 7)
    return [v * 255 // 7 for c in out for v in c]
