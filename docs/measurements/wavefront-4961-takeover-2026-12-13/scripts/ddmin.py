#!/usr/bin/env python3
# usage: ddmin.py CC LIST TARGET  -- smallest subset S of LIST's units before TARGET such that TARGET, restored, writes a
# different object with the pool on than off when compiled after S in one batch. One locked run per test.
import subprocess, sys, os
cc, listf, target = sys.argv[1], sys.argv[2], sys.argv[3]
W = os.path.expanduser('~/buster-fast-bench/wf-4961-claude')
units = [l.strip() for l in open(listf) if l.strip()]
prefix = units[:units.index(target)]
C = '/var/lib/buster-9700x/corpora/preprocessor-391e729af658'; M = C + '/libc/musl'
MF = ['-w', '-std=c99', '-nostdinc', '-ffreestanding', '-D_XOPEN_SOURCE=700', '-I' + M + '/arch/x86_64', '-I' + M + '/arch/generic',
      '-I' + C + '/musl-generated/obj/src/internal', '-I' + M + '/src/include', '-I' + M + '/src/internal', '-I' + C + '/musl-generated/obj/include', '-I' + M + '/include']
out = '/dev/shm/wf4961dd'
tests = 0
def run(s):
    global tests
    tests += 1
    for d in ('on', 'off'):
        os.makedirs(out + '/' + d, exist_ok=True)
        for f in os.listdir(out + '/' + d): os.unlink(out + '/' + d + '/' + f)
    files = s + [target]
    r1 = subprocess.run([W + '/lock.sh', 'wf 4961 pool ddmin', '60', cc, '-c'] + MF + ['--preamble-trace'] + files, cwd=out + '/on', capture_output=True, text=True)
    r2 = subprocess.run([W + '/lock.sh', 'wf 4961 pool ddmin', '60', cc, '-c'] + MF + ['--no-preamble-pool'] + files, cwd=out + '/off', capture_output=True, text=True)
    b = os.path.basename(target)[:-2] + '.o'
    restored = ('restored ' + target + ' ') in r1.stderr
    try:
        differ = open(out + '/on/' + b, 'rb').read() != open(out + '/off/' + b, 'rb').read()
    except FileNotFoundError:
        differ = False
    return restored and differ
assert run(prefix), "the full prefix does not reproduce"
n = 2
s = prefix
while len(s) >= 2:
    chunk = (len(s) + n - 1) // n
    parts = [s[i:i + chunk] for i in range(0, len(s), chunk)]
    reduced = False
    for i in range(len(parts)):
        comp = [u for j, p in enumerate(parts) if j != i for u in p]
        if run(comp):
            s = comp; n = max(n - 1, 2); reduced = True; break
    if not reduced:
        if n >= len(s): break
        n = min(len(s), n * 2)
print("tests=%d minimal prefix (%d units):" % (tests, len(s)))
for u in s: print(" ", u.replace(M + '/', ''))
