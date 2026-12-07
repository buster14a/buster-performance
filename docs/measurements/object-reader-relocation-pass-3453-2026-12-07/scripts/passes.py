#!/usr/bin/env python3
# passes.py EXE HIST [DEPTH]: stephist's counts by the inlined frame DEPTH below the outermost one (default 1: the
# pass the reader calls), from llvm-addr2line -i.
import subprocess, sys, collections
exe, hist = sys.argv[1], sys.argv[2]
depth = int(sys.argv[3]) if len(sys.argv) > 3 else 1
rows = [l.split() for l in open(hist) if not l.startswith('#')]
tot = collections.Counter()
for o, c in rows:
    pass
addrs = [hex(int(o, 16) + 0x400000) for o, c in rows]
out = subprocess.run(['/usr/bin/llvm-addr2line', '-i', '-f', '-a', '-e', exe] + addrs, capture_output=True, text=True).stdout.split('\n')
chains = []
for l in out:
    if l.startswith('0x'):
        chains.append([])
    elif l and chains is not None and len(chains) > 0:
        chains[-1].append(l)
for (o, c), ch in zip(rows, chains):
    fns = ch[0::2]
    lines = ch[1::2]
    k = len(fns) - 1 - depth
    key = fns[k] if k >= 0 else fns[-1] + ' (own)'
    tot[key] += int(c)
for k, v in tot.most_common(30):
    print(v, k)
print(sum(tot.values()), 'total')
