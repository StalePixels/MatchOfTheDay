#!/usr/bin/env python3
"""Runs plans on the Next: the program starts from NextZXOS in Pinesy, and a plan
presses keys and reads its variables.  usage: next.py PLAN ...

PINESY_HARNESS is the folder of pinesy-harness, PINESY_HARNESS_IMAGES a folder for
the copies of the SD card. MATCH_BUILD is `release` (the default) or `debug`."""
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
OUT = os.path.join(ROOT, 'build', 'test')
DISK = 'Match Of The Day Tape Master Disk - Side A.dsk'


def run(plan):
    """Returns the lines that the plan printed."""
    harness = os.environ.get('PINESY_HARNESS') or sys.exit('PINESY_HARNESS: the folder of pinesy-harness')
    if not os.environ.get('PINESY_HARNESS_IMAGES'):
        sys.exit('PINESY_HARNESS_IMAGES: a folder for the copies of the SD card')
    build = os.path.join(ROOT, 'build', os.environ.get('MATCH_BUILD', 'release'))
    out = os.path.join(OUT, plan)
    os.makedirs(out, exist_ok=True)
    scn = os.path.join(OUT, plan + '.scn')
    lines = open(os.path.join(HERE, plan + '.plan.lua')).read().splitlines()
    more = '\n'.join(x[4:] for x in lines if x.startswith('--! '))      # directives of the harness
    with open(scn, 'w') as f:
        f.write('put %s/MatchOfTheDay.nex /match/MatchOfTheDay.nex\nautostart .cd "/match"\n' % build)
        if '--no-disk' not in lines:        # a put line has no names with spaces, so NextBASIC gives the name
            link = os.path.join(OUT, 'side-a.dsk')
            if not os.path.exists(link):
                os.symlink(os.path.join(ROOT, 'original', DISK), link)
            f.write('put %s /match/a.dsk\nautostart COPY "a.dsk" TO "%s"\n' % (link, DISK))
        net = '--network' in lines          # at real speed
        f.write('autostart .nexload MatchOfTheDay.nex\n%sseconds %d\ntimeout %d\n%s\n'
                % ('' if net else 'no-network\nmame -nothrottle\n', 300 if net else 900, 320 if net else 170, more))
    env = dict(os.environ, PINESY_HARNESS_PROBE=os.path.join(HERE, 'next.lua'), PINESY_HARNESS_RUNS=OUT,
               MATCH_MAP=os.path.join(build, 'tmp', 'MatchOfTheDay.map'), MATCH_PLAN=os.path.join(HERE, plan + '.plan.lua'), MATCH_OUT=out)
    r = subprocess.run([sys.executable, os.path.join(harness, 'run.py'), scn], env=env, stdout=subprocess.PIPE,
                       stderr=subprocess.STDOUT, text=True)
    latest = os.path.realpath(os.path.join(OUT, plan, 'latest'))
    try:
        log = open(os.path.join(latest, 'mame.log'), errors='replace').read().splitlines()
    except OSError:
        return [r.stdout[-900:]]
    image = os.path.join(latest, 'sd.img')
    if os.path.islink(image) and os.path.exists(image):
        os.remove(os.path.realpath(image))
    said = [x[9:] for x in log if x.startswith('harness: say') or x.startswith('harness: expect')]
    return said or log[-12:]


if __name__ == '__main__':
    good = True
    with ThreadPoolExecutor(2) as pool:
        for name, said in zip(sys.argv[1:], pool.map(run, sys.argv[1:])):
            print('==', name, '\n   ' + '\n   '.join(said))
            good &= any('END' in x for x in said) and not any('DIFFERENT' in x for x in said)
    sys.exit(not good)
