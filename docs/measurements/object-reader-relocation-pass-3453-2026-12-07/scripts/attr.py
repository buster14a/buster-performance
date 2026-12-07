#!/usr/bin/env python3
# attr.py EXE HIST [by]: stephist's counts by innermost inlined function (default) or by function:line (by=line).
import subprocess, sys, collections
exe, hist = sys.argv[1], sys.argv[2]
by = sys.argv[3] if len(sys.argv) > 3 else 'func'
A2L = '/usr/bin/llvm-addr2line'
rows = [l.split() for l in open(hist) if not l.startswith('#')]
addrs = [hex(int(o, 16) + 0x400000) for o, c in rows]
out = subprocess.run([A2L, '-f', '-e', exe] + addrs, capture_output=True, text=True).stdout.split('\n')
tot = collections.Counter()
for i, (o, c) in enumerate(rows):
    fn = out[2 * i]; loc = out[2 * i + 1].split('/')[-1].split(' ')[0]
    key = fn if by == 'func' else '%s %s' % (fn, loc)
    tot[key] += int(c)
for k, v in tot.most_common():
    print(v, k)
