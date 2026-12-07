#!/usr/bin/env python3
# inl.py EXE HIST FUNCTION SOURCE: stephist's counts by the line of FUNCTION's own frame in each address's inline
# chain, in line order, with SOURCE's text.
import subprocess, sys, collections
exe, hist, fn, src = sys.argv[1:5]
rows = [l.split() for l in open(hist) if not l.startswith('#')]
addrs = [hex(int(o, 16) + 0x400000) for o, c in rows]
out = subprocess.run(['/usr/bin/llvm-addr2line', '-i', '-f', '-a', '-e', exe] + addrs, capture_output=True, text=True).stdout.split('\n')
chains = []
for l in out:
    if l.startswith('0x'): chains.append([])
    elif l and chains: chains[-1].append(l)
tot = collections.Counter()
for (o, c), ch in zip(rows, chains):
    fns = ch[0::2]; lines = ch[1::2]
    for f, l in zip(fns, lines):
        if f == fn:
            tot[int(l.rsplit(':', 1)[1].split(' ')[0])] += int(c)
            break
text = open(src).read().split('\n')
for k in sorted(tot):
    print('%7d %5d %s' % (tot[k], k, text[k - 1].strip()[:150] if k > 0 else ''))
print(sum(tot.values()), 'total')
