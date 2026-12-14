#!/usr/bin/env python3
# Directive names and near-misses compiled by two builds, each as a live directive and inside a skipped group (#if 0):
# the status, what is printed, the reason for leaving and the object must be the same. Run from a scratch directory.
# Usage: dname_check.py BASE HEAD    (2026-12-02: 580 units, 0 differ)
import hashlib, os, subprocess, sys
base, head = sys.argv[1], sys.argv[2]
names = ['if', 'ifdef', 'ifndef', 'elif', 'else', 'endif', 'define', 'undef', 'include', 'include_next', 'pragma', 'line',
         'error', 'warning', 'assert', 'ident', 'sccs', 'import', 'embed', 'elifdef', 'elifndef', '']
variants = set()
for n in names:
    variants.add(n)
    for s in ['x', '_', '1', 'A', '$', 's', '_next', 'next', 'e']:
        variants.add(n + s)
    if n:
        variants.add(n[:-1])
    variants.add(n.upper())
    variants.add(n.capitalize())
variants |= {'include_nex', 'include_nextt', 'include_nexT', 'include_ne', 'includenext', 'a' * 15, 'a' * 16, 'a' * 17,
             'include_next_', 'if if', 'ifdef\\\n X'}
diffs = count = 0
for v in sorted(variants):
    for live in (True, False):
        text = ('#%s X 1\n' % v if live else '#if 0\n#%s X 1\n#endif\n' % v) + 'int run(int v) { return v; }\n'
        open('u.c', 'w').write(text)
        outs = []
        for c in (base, head):
            env = dict(os.environ, BUSTER_TEST_TAPE_BAILS='b.txt')
            for f in ('b.txt', 'o.o'):
                if os.path.exists(f):
                    os.remove(f)
            p = subprocess.run([c, '--tape', '-c', '-w', 'u.c', '-o', 'o.o'], capture_output=True, env=env, timeout=30)
            bail = open('b.txt').read().split('\t')[0] if os.path.exists('b.txt') else ''
            digest = hashlib.sha256(open('o.o', 'rb').read()).hexdigest() if os.path.exists('o.o') else '-'
            outs.append((p.returncode, p.stderr.replace(b'u.c', b''), bail, digest))
        count += 1
        if outs[0] != outs[1]:
            diffs += 1
            print('DIFF', repr(v), live, outs[0][:3], outs[1][:3])
print(count, 'units,', diffs, 'differ')
