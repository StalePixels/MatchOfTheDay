#!/usr/bin/env python3
"""Runs the rules of the finished NEX in a Z80 emulator on this computer, and compares
them with the same rules compiled for this computer.

rules.py shows that the rules are those of the original. This shows that the compiler
for the Z80 made the same of them. The code is taken from the NEX as it is.

  usage: z80.py [-b release|debug] [-w WEEKS] SEED ...

TICKS names the program z88dk-ticks.
"""
import argparse
import ctypes
import os
import random
import re
import subprocess
import sys

import rules
from original import ROOT, program

OUT = rules.OUT
STATE, TABLES, DRIVER, STEPS, STACK = 0x0000, 0x4000, 0x6000, 0x6100, 0x60F0
ORDER = [5, 2, 0, 1, 3, 4, 6, 7] + list(range(8, 112))
POKE, CALL, END = 1, 2, 0


def nex_banks(path):
    d = path.read_bytes()
    at, banks = 512, {}
    for n in ORDER:
        if d[18 + n]:
            banks[n] = d[at:at + 16384]
            at += 16384
    return banks


def symbols(path):
    out = {}
    for line in path.read_text().splitlines():
        m = re.match(r'^_(\w+)\s+= \$(\w+)', line)
        if m:
            out[m[1]] = int(m[2], 16) & 0xFFFF
    return out


def driver():
    """Takes the steps: 1, address, value: a poke. 2, address, 0: a call. 0: the end."""
    code = bytes([0x31, STACK & 255, STACK >> 8, 0x21, STEPS & 255, STEPS >> 8])        # ld sp : ld hl,STEPS
    loop = DRIVER + len(code)
    body = [0x7E, 0x23, 0x5E, 0x23, 0x56, 0x23, 0x4E, 0x23,         # ld a,(hl) : ld de : ld c
            0xB7, 0x28, 0x10,                                       # or a : jr z,end
            0x3D, 0x20, 0x04, 0x79, 0x12, 0x18, 0xEE,               # dec a : jr nz,call : ld a,c : ld (de),a : jr loop
            0xE5, 0xEB, 0xCD, 0, 0, 0xE1, 0x18, 0xE6, 0x00,         # push hl : ex de,hl : call jump : pop hl : jr loop
            0x18, 0xFE, 0xE9]                                       # end: jr end;  jump: jp (hl)
    end = loop + 27
    jump = loop + 29
    body[21], body[22] = jump & 255, jump >> 8
    body[10] = 27 - 11
    return code + bytes(body), end


def plan(lib, seed, weeks):
    """The steps of a career, taken with the rules of this computer as it goes."""
    mem = (ctypes.c_uint8 * 65536).in_dll(lib, 'mem')
    mem[:] = program()[0]
    rnd, steps = random.Random(seed), []

    def poke(a, v):
        steps.append((POKE, a - 0x5000, v))
        mem[a] = v

    def call(name):
        steps.append((CALL, name, 0))
        r = getattr(lib, name)
        r.restype = ctypes.c_void_p
        return (r() or 0) & 255

    for a, b in enumerate((seed * 7919 & 0x7FFFFFFF).to_bytes(4, 'little')):
        poke(0x88ED + a, b)
    call('game_new')
    poke(0x8908, 61 + rnd.randrange(20))
    for _ in range(weeks * 30):
        slot, event = mem[0x8907], mem[0x88C0 + mem[0x8907] - 1] & 0x7F
        ours = mem[0x8908]
        club = 0x8424 + 55 * (mem[0x7ED4 + 17 * (ours - 1) + 16] - 1)
        if slot == 1:
            poke(club + 53, 0)
            poke(club + 48, 9)
            if seed % 2:
                poke(club + 45, 150)
            if rnd.random() < .3:
                poke(0x893E + rnd.randrange(16), rnd.randrange(2))
            if rnd.random() < .3:
                poke(0x8916 + rnd.randrange(14), rnd.randrange(1, 6))
            if rnd.random() < .3:
                poke(0x892A + rnd.randrange(14), rnd.randrange(1, 6) | rnd.randrange(1, 5) << 3)
            if rnd.random() < .2 and mem[0x8906] < 29 and not mem[0x89C4]:
                poke(0x890E, rnd.randrange(1, 4))
                poke(0x89B6, rnd.randrange(1, 5))
                poke(0x89B7, rnd.randrange(5, 30))
                call('scout_send')
        call('scout_reports')
        if event == 12:
            call('our_choice')
            call('cup_play' if mem[0x8905] == 3 else 'league_day')
        elif event == 3 and mem[0x89D1] == 1 and rnd.random() < .6:
            poke_word('market_price', 4000, lib, steps)
            call('market_sell')
        elif event == 3 and mem[0x89D1] == 2 and rnd.random() < .5:
            call('job_take')
        if mem[0x898E] and rnd.random() < .1:
            n = club_man(mem, mem[0x898E], mem[0x898F])
            if n:
                poke_word('market_place', 0 | 1 << 8, lib, steps)
                call('market_buy')
        if call('slot_done') == 2:
            call('season_end')
    return steps, bytes(mem[0x5FB4:0x8ABB])


def club_man(mem, team, place):
    a = 0x8424 + 55 * (mem[0x7ED4 + 17 * (team - 1) + 16] - 1) + 2 * (place - 1)
    return mem[a] | mem[a + 1] << 8


def poke_word(name, v, lib, steps):
    steps.append((POKE, name, v & 255))
    steps.append((POKE, name + '+1', v >> 8))
    if name == 'market_place':
        ctypes.c_uint8.in_dll(lib, 'market_place').value = v & 255
        ctypes.c_uint8.in_dll(lib, 'market_paid').value = v >> 8
    else:
        ctypes.c_uint16.in_dll(lib, name).value = v


def run(ticks, image, sym, steps, name):
    """The state after the steps, and the T-states."""
    m, part = bytearray(image), []
    code, end = driver()
    m[DRIVER:DRIVER + len(code)] = code
    # the room for steps is small, so a run takes a part of them and the next goes on
    room, total = (0x8000 - STEPS) // 4 - 1, 0
    for i in range(0, len(steps), room):
        part = steps[i:i + room]
        b = bytearray()
        for op, a, v in part:
            if isinstance(a, str):
                n, _, o = a.partition('+')
                a = sym[n] + int(o or 0)
            b += bytes((op, a & 255, a >> 8, v))
        b += bytes(4)
        m[STEPS:STEPS + len(b)] = b
        src, out = OUT / (name + '.bin'), OUT / (name + '.out')
        src.write_bytes(m)
        r = subprocess.run([ticks, '-mz80n', '-pc', '%04x' % DRIVER, '-end', '%04x' % end, '-counter', '400000000000', '-output', str(out), str(src)],
                           capture_output=True, text=True)
        m = bytearray(out.read_bytes()[:65536])
        found = re.search(r'\d+', r.stdout)
        total += int(found.group()) if found else 0
    for f in (src, out):
        f.unlink()
    return bytes(m[0x0FB4:0x3ABB]), total


def main():
    p = argparse.ArgumentParser()
    p.add_argument('-b', default='release')
    p.add_argument('-w', type=int, default=40)
    p.add_argument('seed', type=int, nargs='+')
    a = p.parse_args()
    ticks = os.environ.get('TICKS') or sys.exit('TICKS: the program z88dk-ticks')
    build = ROOT / 'build' / a.b
    banks, sym = nex_banks(build / 'MatchOfTheDay.nex'), symbols(build / 'tmp' / 'MatchOfTheDay.map')
    first = program()[0]
    m = bytearray(65536)
    m[STATE:STATE + 0x4000] = first[0x5000:0x9000]
    m[0x1E8:0x1EC] = first[0x9ACD:0x9AD1]           # files.c puts them there
    m[TABLES:TABLES + 0x2000] = first[0xCE00:0xEE00]
    m[0x8000:0xC000], m[0xC000:] = banks[2], banks[22]
    lib, bad = rules.library(), 0
    for seed in a.seed:
        steps, want = plan(lib, seed, a.w)
        got, t = run(ticks, m, sym, steps, 'z80-%d' % os.getpid())
        x, y = bytearray(got), bytearray(want)
        for i, n in rules.WORK:
            x[i - 0x5FB4:i - 0x5FB4 + n] = y[i - 0x5FB4:i - 0x5FB4 + n]
        wrong = [0x5FB4 + i for i in range(len(x)) if x[i] != y[i]]
        calls = sum(op == CALL for op, _, _ in steps)
        print('seed %d: %d calls, %.0f s at 28 MHz: %s' % (seed, calls, t / 28e6, 'the same' if not wrong else 'DIFFERENT at ' + ' '.join('%04X' % k for k in wrong[:10])), flush=True)
        bad += bool(wrong)
    sys.exit(bad != 0)


if __name__ == '__main__':
    main()
