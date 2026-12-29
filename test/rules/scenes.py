#!/usr/bin/env python3
"""Plays each of the 20 scenes of the highlights, in both directions, with the
original's code and with ours. After each pass every man must be at the same place.

  usage: scenes.py           needs SkoolKit and cc
"""
import ctypes
import subprocess
import sys

from original import FRAME, ROOT, Original, program

OUT = ROOT / 'build' / 'test'
PASS, ERASE, START = 0xDB14, 0xDE2A, 0xDBE2


def library():
    OUT.mkdir(parents=True, exist_ok=True)
    lib = OUT / 'libscenes.so'
    src = [ROOT / 'test' / 'rules' / 'scenes.c', ROOT / 'src' / 'rules' / 'core.c']
    subprocess.run(['cc', '-DHOST', '-O1', '-w', '-Wl,-w', '-shared', '-fPIC', '-I', str(ROOT / 'src'), '-o', str(lib)] + [str(p) for p in src], check=True)
    return ctypes.CDLL(str(lib))


def main():
    lib = library()
    (ctypes.c_uint8 * 16384).in_dll(lib, 'part')[:] = program()[1]
    o = Original()
    # bank 3 comes in when the program writes to the port
    for i, b in enumerate((0x01, 0xFD, 0x7F, 0x3E, 0x13, 0xED, 0x79, 0xC9)):
        o[0x5B10 + i] = b
    o.call(0x5B10)
    out, passes = (ctypes.c_uint8 * 36)(), 0
    o[0x5B00], o[0x5B01] = 0x18, 0xFE           # the end of a scene comes here
    for scene in range(1, 21):
        for back in (0, 1):
            o[0xED21] = scene | back << 7
            o.call(START)
            lib.scene_start(scene, back)
            for n in range(2000):
                # one pass of the original, from its loop, with no wait for frames
                o.w16(0x5FAE, 0x5B00)
                o.s.registers[12] = 0x5FAE
                o.s.registers[26] = 0
                o.pc = 0xDB16
                o.s.trace(o.pc, PASS, 0, o.t + 4 * FRAME, 0, None, None, None, None, None)
                o.pc = o.s.registers[24]
                over = lib.scene_pass(out) & 255
                ours = [tuple(out[4 * i:4 * i + 4]) for i in range(9)]
                if o.pc != PASS:
                    if not over:
                        sys.exit('scene %d, %d: the original ends at pass %d, at %04x' % (scene, back, n, o.pc))
                    break
                if over:
                    sys.exit('scene %d, %d: ours ends at pass %d' % (scene, back, n))
                for i in range(9):
                    a = 0xEBF8 + 33 * i
                    if ours[i][0] != o[a + 0x16] or ours[i][0] and ours[i][1:] != (o[a], o[a + 2], o[a + 0x1B]):
                        sys.exit('DIFFERENT scene %d, %d, pass %d, man %d: original %s, ours %s'
                                 % (scene, back, n, i, (o[a + 0x16], o[a], o[a + 2], o[a + 0x1B]), ours[i]))
                passes += 1
            else:
                sys.exit('scene %d has no end' % scene)
    print('20 scenes in 2 directions: %d passes the same' % passes)


if __name__ == '__main__':
    main()
