#!/usr/bin/env python3
"""Runs a plan on the Next: the program starts from NextZXOS in Pinesy, and the
plan presses keys and reads its variables.  usage: next.py PLAN ...

PINESY_HARNESS is the folder of pinesy-harness, PINESY_HARNESS_IMAGES a folder
for the copies of the SD card. SKATE_BUILD is `release` or `debug`."""
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
OUT = os.path.join(ROOT, 'build', 'test')


def run(plan, seconds=90, build=None, lines='', name=None, env=None):
    """Returns the lines that the plan printed, and the folder of its files."""
    name = name or plan
    harness = os.environ.get('PINESY_HARNESS') or sys.exit('PINESY_HARNESS: the folder of pinesy-harness')
    if not os.environ.get('PINESY_HARNESS_IMAGES'):
        sys.exit('PINESY_HARNESS_IMAGES: a folder for the copies of the SD card')
    build = os.path.join(ROOT, 'build', build or os.environ.get('SKATE_BUILD', 'release'))
    out = os.path.join(OUT, name)
    os.makedirs(out, exist_ok=True)
    scn = os.path.join(OUT, name + '.scn')
    with open(scn, 'w') as f:
        f.write('put %s/SkateCrazy.nex /skate/SkateCrazy.nex\nput %s/original/SKATECRZ.TAP /skate/SKATECRZ.TAP\n'
                'autostart .cd "/skate"\nautostart .nexload SkateCrazy.nex\nno-network\nmame -nothrottle\n'
                'seconds %d\ntimeout 170\n%s' % (build, ROOT, seconds, lines))
    env = dict(os.environ, PINESY_HARNESS_PROBE=os.path.join(HERE, 'next.lua'), PINESY_HARNESS_RUNS=OUT,
               SKATE_MAP=os.path.join(build, 'tmp', 'SkateCrazy.map'), SKATE_PLAN=os.path.join(HERE, plan + '.plan.lua'), SKATE_OUT=out, **(env or {}))
    r = subprocess.run([sys.executable, os.path.join(harness, 'run.py'), scn], env=env, stdout=subprocess.PIPE,
                       stderr=subprocess.STDOUT, text=True)
    latest = os.path.realpath(os.path.join(OUT, name, 'latest'))
    try:
        log = open(os.path.join(latest, 'mame.log'), errors='replace').read().splitlines()
    except OSError:
        return [r.stdout[-600:]], out
    image = os.path.join(latest, 'sd.img')
    if os.path.islink(image) and os.path.exists(image):
        os.remove(os.path.realpath(image))
    said = [x[9:] for x in log if x.startswith('harness: say') or x.startswith('harness: expect')]
    return said or log[-12:], out


if __name__ == '__main__':
    good = True
    with ThreadPoolExecutor(3) as pool:
        for name, (said, out) in zip(sys.argv[1:], pool.map(run, sys.argv[1:])):
            print('==', name, '\n   ' + '\n   '.join(said))
            good &= any('END' in x for x in said) and not any('DIFFERENT' in x for x in said)
    sys.exit(not good)
