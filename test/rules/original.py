"""The original on a simulated 128K Spectrum, from the player's own disk image.

It needs SkoolKit. Nothing of the original is in this file: the program comes
from original/ through tools/map/disk.py.
"""
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools' / 'map'))
import disk  # noqa: E402
from skoolkit import CSimulator  # noqa: E402
from skoolkit.pagingtracer import Memory  # noqa: E402
from skoolkit.simutils import from_memory  # noqa: E402

FRAME = 70908
START, STOP = 0x91DD, 0x5B00
ROWS = ['cZXCV', 'ASDFG', 'QWERT', '12345', '09876', 'POIUY', 'eLKJH', 'sSMNB']


def program():
    """The 64K that the loader leaves, and bank 3 of a 128K."""
    d = disk.image()
    f = disk.files(d)
    m, high = bytearray(65536), bytearray(16384)
    part = bytes(d[p] for p in f['MOTD.BIN'])
    m[0x5FB4:0x5FB4 + len(part)] = part
    part = bytes(d[p] for p in f['HIGH.BIN'])
    high[:len(part)] = part
    m[0x5FB3] = 1
    return m, high


class Original:
    def __init__(self, seed=0x1234):
        m, high = program()
        m[0x5C78:0x5C7A] = seed.to_bytes(2, 'little')
        banks = [bytearray(16384) for _ in range(8)]
        banks[5][:], banks[2][:], banks[0][:], banks[3][:] = m[0x4000:0x8000], m[0x8000:0xC000], m[0xC000:], high
        self.M = Memory(banks, 0x10, '128K')
        self.M.convert()
        self.kb, self.border = [0] * 8, 0
        self.s = from_memory(CSimulator, self.M, {'PC': START, 'SP': 0x5FB0}, {'iff': 0, 'im': 1})
        self.s.set_tracer(self)
        self.pc = START

    def read_port(self, registers, port):
        if port & 1 == 0:
            v = 0
            for i in range(8):
                if not port >> (8 + i) & 1:
                    v |= self.kb[i]
            return (v | 0x40) ^ 0xFF
        return 0xFF

    def write_port(self, registers, port, v, offset=0):
        if port & 0x8002 == 0:
            self.M.out7ffd(v)
        if port & 1 == 0:
            self.border = v & 7

    def keys(self, k=''):
        self.kb = [0] * 8
        for c in k:
            for i, row in enumerate(ROWS):
                if c in row:
                    self.kb[i] |= 1 << row.index(c)

    @property
    def t(self):
        return self.s.registers[25]

    def run(self, stop=0x10000, frames=50):
        """Runs to an address or for a time. True when it came to the address."""
        self.s.trace(self.pc, stop, 0, self.t + int(frames * FRAME), 1, None, None, None, None, None)
        self.pc = self.s.registers[24]
        return self.pc == stop

    def call(self, at, stop=STOP, frames=100000, **reg):
        """Calls one routine, with no interrupts, to its end or to an address."""
        r = self.s.registers
        names = dict(a=0, f=1, b=2, c=3, d=4, e=5, h=6, l=7, ix=8, iy=10, sp=12)
        for k, v in reg.items():
            if k in ('ix', 'iy', 'sp'):
                r[names[k]], r[names[k] + 1] = v >> 8, v & 255
            elif len(k) == 2:
                r[names[k[0]]], r[names[k[1]]] = v >> 8, v & 255
            else:
                r[names[k]] = v
        r[12] = 0x5FAE
        self.w16(0x5FAE, STOP)
        self.s.trace(at, stop, 0, self.t + int(frames * FRAME), 0, None, None, None, None, None)
        self.pc = r[24]
        if self.pc != stop:
            raise RuntimeError('no return from %04x, at %04x' % (at, self.pc))

    def quiet(self):
        """Leaves out what waits for frames or for a key: fades and pauses."""
        for a in (0xB102, 0xB103, 0xB0EA, 0xB14F, 0xB151, 0xBF10, 0xBEDE):
            self[a] = 0xC9

    def __getitem__(self, a):
        if isinstance(a, slice):
            out, x = b'', a.start
            while x < a.stop:
                n = min(a.stop - x, 16384 - (x & 16383))
                out += bytes(self.M.memory[x >> 14][x & 16383:(x & 16383) + n])
                x += n
            return out
        return self.M.memory[a >> 14][a & 16383]

    def __setitem__(self, a, v):
        self.M.memory[a >> 14][a & 16383] = v

    def w(self, a):
        return self[a] | self[a + 1] << 8

    def w16(self, a, v):
        self[a], self[a + 1] = v & 255, v >> 8

    def tap(self, k, down=6, up=10):
        self.keys(k)
        self.run(frames=down)
        self.keys()
        self.run(frames=up)

    def picture(self, name, scale=2):
        from PIL import Image
        s = self[0x4000:0x5B00]
        im = Image.new('RGB', (256, 192))
        px = im.load()
        for y in range(192):
            o = (y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2
            for x in range(256):
                a = s[6144 + (y >> 3) * 32 + (x >> 3)]
                c = a & 7 if s[o + (x >> 3)] >> (7 - (x & 7)) & 1 else a >> 3 & 7
                v = 255 if a & 64 else 205
                px[x, y] = (v * (c >> 1 & 1), v * (c >> 2 & 1), v * (c & 1))
        im.resize((256 * scale, 192 * scale), Image.NEAREST).save(name)
