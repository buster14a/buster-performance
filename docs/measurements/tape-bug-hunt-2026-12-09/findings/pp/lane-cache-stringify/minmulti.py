#!/usr/bin/env python3
"""Minimize a multi-unit project: minmulti.py DIR OUTDIR [flags...]  (units = u*.c v*.c sorted as in file 'order' if present)"""
import sys, os, shutil, subprocess
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import h

src, out = sys.argv[1], sys.argv[2]
extra = sys.argv[3:] or ['--lanes', '1']
wd = os.path.join(h.SCR, 'pp-w', 'min-%d' % os.getpid())


def load(d):
    files = {}
    for root, _, fs in os.walk(d):
        for f in fs:
            p = os.path.join(root, f)
            rel = os.path.relpath(p, d)
            if rel.endswith('.c') or rel.endswith('.h'):
                if not rel.startswith('single'):
                    files[rel] = open(p).read()
    return files


def differs(files, units):
    if os.path.isdir(wd):
        shutil.rmtree(wd)
    os.makedirs(os.path.join(wd, 'single'))
    os.makedirs(os.path.join(wd, 'inc'))
    for k, v in files.items():
        h.wr(os.path.join(wd, k), v)
    flags = ['-I.'] + extra
    rc, _, err = h.run([h.B, '-c'] + flags + units, wd, {'BUSTER_TEST_TAPE_BAILS': os.path.join(wd, 'bails')}, timeout=60)
    if rc != 0 or err or os.path.exists(os.path.join(wd, 'bails')):
        return False
    d = False
    for u in units:
        o = u[:-2] + '.o'
        rc1, _, err1 = h.run([h.B, '-c'] + flags + [u, '-o', 'single/' + o], wd, {'BUSTER_TEST_TAPE_BAILS': os.path.join(wd, 'bails')})
        if rc1 != 0 or err1 or os.path.exists(os.path.join(wd, 'bails')):
            return False
        if open(os.path.join(wd, o), 'rb').read() != open(os.path.join(wd, 'single', o), 'rb').read():
            d = True
    return d


files = load(src)
order = os.path.join(src, 'order')
units = open(order).read().split() if os.path.exists(order) else sorted(k for k in files if k.endswith('.c'))
assert differs(files, units), 'does not differ at the start'
# drop units
changed = True
while changed:
    changed = False
    for u in list(units):
        if len(units) > 1:
            t = [x for x in units if x != u]
            if differs(files, t):
                units = t
                changed = True
# drop files' lines, chunks first
for k in list(files):
    if k.endswith('.c') and k not in units:
        del files[k]
changed = True
while changed:
    changed = False
    for k in sorted(files):
        lines = files[k].split('\n')
        n = len(lines)
        size = max(1, n // 2)
        while size >= 1:
            i = 0
            while i < len(lines):
                t = lines[:i] + lines[i + size:]
                f2 = dict(files)
                f2[k] = '\n'.join(t)
                if f2[k] != files[k] and differs(f2, units):
                    lines = t
                    files = f2
                    changed = True
                else:
                    i += size
            size //= 2
    # drop whole headers that are empty
    for k in list(files):
        if k.endswith('.h') and files[k].strip() == '':
            f2 = dict(files)
            f2[k] = ''
            files = f2
if os.path.isdir(out):
    shutil.rmtree(out)
os.makedirs(out)
for k, v in files.items():
    h.wr(os.path.join(out, k), v if v.endswith('\n') or not v else v + '\n')
open(os.path.join(out, 'order'), 'w').write(' '.join(units) + '\n')
print('units:', units)
for k in sorted(files):
    print('==', k)
    print(files[k])
