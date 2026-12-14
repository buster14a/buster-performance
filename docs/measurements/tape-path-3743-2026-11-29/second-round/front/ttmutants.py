#!/usr/bin/env python3
# ttmutants.py [NAME...]: each of mutants.py's faults built into test-tape (tt_main.c), which must fail.
import subprocess, sys, re
src = open('mutants.py').read()
MUT = {}
exec(src[src.index('MUT = {'):src.index('names = sys.argv')], {}, MUT)
MUT = MUT['MUT']
SRC = '/home/user/buster/src/buster/compiler/c_tape_front.c'
orig = open(SRC).read()
names = sys.argv[1:] or list(MUT)
try:
    for name in names:
        old, new = MUT[name]
        if orig.count(old) != 1: print(name, 'no longer applies'); continue
        open(SRC, 'w').write(orig.replace(old, new))
        r = subprocess.run(['clang', '-O1', '-march=native', '-I/home/user/buster/src', '-fwrapv', '-funsigned-char', '-fno-strict-aliasing', '-w', '/home/user/work/int/tt_main.c', '/home/user/buster/src/buster/compiler/c_tape.c', '-o', '/tmp/claude-0/tt-m'], capture_output=True, text=True)
        if r.returncode != 0: print(name, 'does not build'); continue
        t = subprocess.run(['/tmp/claude-0/tt-m'], capture_output=True, text=True)
        fails = [l for l in t.stdout.splitlines() if 'answered' in l or 'expected' in l or 'gave' in l]
        print(name, 'caught: ' + (fails[0][:110] if fails else 'status %d %s' % (t.returncode, t.stdout.strip().splitlines()[-1][:90] if t.stdout.strip() else '')) if t.returncode != 0 or fails else 'SURVIVED test-tape')
finally:
    open(SRC, 'w').write(orig)
