#!/usr/bin/env python3
"""Takes the steps of season.plan.lua again, with the rules on the computer, and
compares the state after each one.  usage: season.py PLAN ..., after next.py"""
import ctypes
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, 'test', 'rules'))
import rules  # noqa: E402
from original import program  # noqa: E402

FROM = 0x5FB4


def check(plan):
    OUT = os.path.join(ROOT, 'build', 'test', plan)
    lib = rules.library()
    mem = (ctypes.c_uint8 * 65536).in_dll(lib, 'mem')
    mem[:] = program()[0]
    start = open(os.path.join(OUT, 'start'), 'rb').read()
    mem[FROM:FROM + len(start)] = start
    same = matches = 0
    for line in open(os.path.join(OUT, 'steps')).read().splitlines():
        what, *a = line.split()
        if what == 'poke':
            mem[int(a[0])] = int(a[1])
        elif what == 'slot':
            event = mem[0x88C0 + mem[0x8907] - 1] & 0x7F
            lib.scout_reports()
            if event == 12:
                matches += 1
                lib.cup_play() if mem[0x8905] == 3 else lib.league_day()
            if event == 3:
                mem[0x89D1] = 0
            if lib.slot_done() & 255 == 2:
                lib.season_end()
        elif what == 'same':
            got = bytearray(open(os.path.join(OUT, 'state' + a[0]), 'rb').read())
            want = bytearray(mem[FROM:FROM + len(got)])
            for i, n in rules.WORK:
                got[i - FROM:i - FROM + n] = want[i - FROM:i - FROM + n]
            if got != want:
                bad = [i for i in range(len(got)) if got[i] != want[i]]
                sys.exit('DIFFERENT at step %s, week %d: %s' % (a[0], mem[0x8906], ['%04X %02x %02x' % (FROM + i, want[i], got[i]) for i in bad[:12]]))
            same += 1
    print('%s: %d steps the same, %d matches' % (plan, same, matches))


for name in sys.argv[1:] or ['season', 'season2', 'season3']:
    check(name)
