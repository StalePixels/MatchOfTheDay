#!/usr/bin/env python3
"""Plays whole careers twice: with the original's own code on a simulated
Spectrum, and with src/rules compiled for this computer. Both get the same random
seed and the same decisions. After each step, all of the state must be the same.

An even seed never loses its job, an odd one does. A multiple of 4 goes up at
the end of each season.

  usage: rules.py [-v] [-w WEEKS] SEED ...         needs SkoolKit and cc
"""
import ctypes
import os
import random
import subprocess
import sys

from original import ROOT, Original, program

FROM, TO = 0x5FB4, 0x8ABB
# Working variables: the scenes of a match, the panel, the mark on the desk, the lists.
WORK = (0x88F3, 14), (0x8901, 1), (0x890F, 6), (0x89C5, 5), (0x89D3, 3)
OUT = ROOT / 'build' / 'test'


def library():
    OUT.mkdir(parents=True, exist_ok=True)
    lib = OUT / ('librules%d.so' % os.getpid())
    host = ROOT / 'test' / 'rules' / 'host.c'
    subprocess.run(['cc', '-DHOST', '-O1', '-fwrapv', '-Wall', '-Wextra', '-shared', '-Wl,-w', '-fPIC', '-I', str(ROOT / 'src' / 'rules'), '-o', str(lib), str(host)]
                   + [str(p) for p in sorted((ROOT / 'src' / 'rules').glob('*.c'))], check=True)
    loaded = ctypes.CDLL(str(lib))
    lib.unlink()
    return loaded


class Pair:
    def __init__(self, lib, seed):
        self.lib, self.o = lib, Original()
        self.o.quiet()
        self.mem = (ctypes.c_uint8 * 65536).in_dll(lib, 'mem')
        self.mem[:] = program()[0]
        self.mem[0x5FB3] = 1
        for a, b in enumerate(seed.to_bytes(4, 'little')):
            self.o[0x88ED + a] = self.mem[0x88ED + a] = b & (0x7F if a == 3 else 255)
        self.steps, self.log = 0, '-v' in sys.argv

    def both(self, a, v):
        self.o[a] = self.mem[a] = v

    def same(self, what):
        self.steps += 1
        if self.log:
            print('  ', what, flush=True)
        x, y = bytearray(self.o[FROM:TO]), bytearray(self.mem[FROM:TO])
        for i, n in WORK:
            x[i - FROM:i - FROM + n] = y[i - FROM:i - FROM + n]
        if x == y:
            return
        bad = [FROM + i for i in range(len(x)) if x[i] != y[i]]
        if bad:
            for a in bad[:24]:
                print('  %04X original %02x ours %02x' % (a, x[a - FROM], y[a - FROM]))
            sys.exit('DIFFERENT after %s: %d bytes' % (what, len(bad)))

    def start(self):
        o = self.o
        for a in (0x890E, 0x8908):
            o[a] = 0
        o[0x890B] = o[0x890C] = o[0x890D] = 1
        for i in range(160):
            o[0x8916 + i] = 0
        o[0x8909] = 4
        o.call(0x9270)
        o.call(0x924F)
        o.call(0xBF56)
        o.call(0xC69D)
        o[0x8915] = 1
        self.lib.game_new()
        self.same('the start')


def club(m, team):
    return 0x8424 + 55 * (m[0x7ED4 + 17 * (team - 1) + 16] - 1)


def career(lib, seed, weeks):
    p, rnd = Pair(lib, seed), random.Random(seed)
    o, m, moves = p.o, p.mem, dict(asked=0, cup=0, gone=0, jobs=0, sold=0, bought=0)
    safe = seed % 2 == 0
    p.start()
    p.both(0x8908, 61 + rnd.randrange(20))
    seasons = 0
    for _ in range(weeks * 30):
        ours = m[0x8908]
        event = m[0x88C0 + m[0x8907] - 1] & 0x7F
        if safe and m[0x8907] == 1:            # nobody sacks him: seasons get to their end
            p.both(club(m, ours) + 53, 0)
            p.both(club(m, ours) + 48, 9)
            if seed % 4 == 0:               # and he goes up
                p.both(club(m, ours) + 45, 150)
        if event == 12:
            o.call(0xC97E, a=ours)
            lib.choose_ours()
            p.same('the team')
        # decisions
        if rnd.random() < .3 and m[0x8907] == 1:
            what = rnd.randrange(7)
            if what == 0:
                o.call(0xC97E, a=ours)
                lib.choose_ours()
                p.same('the choice of the team')
            elif what == 1:
                i = rnd.randrange(16)
                p.both(0x893E + i, 1 - m[0x893E + i])
            elif what in (2, 3):
                i = rnd.randrange(16)
                if m[0x8424 + (club(m, ours) - 0x8424) + 2 * i] | m[club(m, ours) + 2 * i + 1]:
                    p.both((0x8916 if what == 2 else 0x892A) + i, rnd.randrange(1, 6) | (0 if what == 2 else rnd.randrange(1, 5) << 3))
            elif what == 4:
                p.both(0x890B + rnd.randrange(3), rnd.randrange(1, 7))
            elif what == 5 and m[0x8906] < 29 and not m[0x89C4]:
                p.both(0x890E, rnd.randrange(1, 4))
                p.both(0x89B6, rnd.randrange(1, 5))
                p.both(0x89B7, rnd.randrange(10, 50))
                p.both(0x89C4, 5)
                o.call(0xC585)
                lib.scout_send()
                p.same('the scout')
        # the slot
        o.call(0x9EEE)
        lib.scout_reports()
        p.same('the reports, job %d' % m[0x890E])
        if event == 12 and m[0x8905] == 3:
            o[0x8915], keep = 0, o[0x8915]
            o.call(0xACCA, stop=0x97A9)
            lib.cup_play()
            moves['cup'] += 1
            o[0x8915] = keep
            p.same('the cup, round %d' % (m[0x88F2] - 1))
        elif event == 12:
            o[0x8915], keep = 0, o[0x8915]
            o.call(0xACCA, stop=0x97DF)
            lib.league_day()
            o[0x8915] = keep
            p.same('round %d' % m[0x890A])
            if m[0x89D0] in (1, 2) and m[0x88C4] == 0x8D:
                moves['gone'] += 1
        elif event == 3 and m[0x89D1] == 1:
            moves['asked'] += 1
            if rnd.random() < .7:
                n = club(m, ours) + 2 * (m[0x89CD] - 1)
                wage = 0x5FB4 + 24 * ((m[n] | m[n + 1] << 8) - 1) + 21
                price = (m[wage] | m[wage + 1] << 8) * 10 & 0xFFFF
                o.w16(0xCF4D, price)
                o.call(0x96C2, stop=0x9E89)
                ctypes.c_uint16.in_dll(lib, 'market_price').value = price
                lib.market_sell()
                moves['sold'] += 1
                p.same('a sale')
        elif event == 3 and m[0x89D1] == 2:
            if rnd.random() < .5:
                o.call(0x9748, stop=0x9E89)
                lib.job_take()
                moves['jobs'] += 1
                p.same('a new job')
        elif event == 13 and m[0x89D0] in (1, 2):
            p.start()
            p.both(0x8908, 61 + rnd.randrange(20))
            continue
        for lst, paid, at, entry in ((0x898E, 1, 0xA0D9, 0xA018), (0x8966, 0, 0xA22B, 0xA192)):
            count = sum(1 for i in range(20) if m[lst + 2 * i])
            if count and rnd.random() < .4:
                i = rnd.randrange(count)
                team, place = m[lst + 2 * i], m[lst + 2 * i + 1]
                n = club(m, team) + 2 * (place - 1)
                if not (m[n] | m[n + 1] << 8):
                    continue
                price = 0
                o[0xA165] = i + 1
                o.call(0xB7C4, a=team)
                o[0x89C7], o[0x89C9], o[0x89CA], o[0x89CB] = team, place, m[n], m[n + 1]
                wage = 0x5FB4 + 24 * ((m[n] | m[n + 1] << 8) - 1) + 21
                price = (m[wage] | m[wage + 1] << 8) * 10 & 0xFFFF
                o.w16(0xCF4D, price)
                o.call(at, stop=entry)
                ctypes.c_uint8.in_dll(lib, 'market_place').value = i
                ctypes.c_uint8.in_dll(lib, 'market_paid').value = paid
                lib.market_buy()
                moves['bought'] += 1
                p.same('a man for %s' % ('money' if paid else 'nothing'))
        # the end of the slot
        o[0x9E85] = 1
        o.s.registers[0] = 1
        season = m[0x8906] == 38 and m[0x8905] == 6 and m[0x8907] == 5
        o.call(0x9E89, stop=0x94FF if season else 0x9EB3)
        r = lib.slot_done() & 255
        p.same('week %d, day %d, slot %d' % (m[0x8906], m[0x8905], m[0x8907]))
        if r == 2:
            seasons += 1
            o.call(0x952D, stop=0x9BE5)
            lib.season_end()
            p.same('the end of season %d' % seasons)
    print('seed %d: %d steps the same, %d seasons, division %d, %s' % (seed, p.steps, seasons, m[0x8909], moves))


if __name__ == '__main__':
    args = [a for a in sys.argv[1:] if a != '-v']
    weeks = 12
    if args and args[0] == '-w':
        weeks, args = int(args[1]), args[2:]
    lib = library()
    for seed in args or ['1']:
        career(lib, int(seed), weeks)
