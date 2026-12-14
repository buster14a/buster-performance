#!/usr/bin/env python3
# byfn.py EXE HIST: instructions by the ELF function symbol whose range holds each address (not by inlined frame).
import subprocess, sys, bisect, collections
syms = []
for l in subprocess.run(['nm', '-S', '--defined-only', sys.argv[1]], capture_output=True, text=True).stdout.splitlines():
    p = l.split()
    if len(p) == 4 and p[2] in 'tT':
        syms.append((int(p[0], 16), int(p[1], 16), p[3]))
syms.sort()
starts = [s[0] for s in syms]
d = collections.Counter()
for l in open(sys.argv[2]):
    p = l.split()
    if len(p) < 2 or p[0] == "#": continue
    a = int(p[0], 16) + 0x400000; c = int(p[1])
    i = bisect.bisect_right(starts, a) - 1
    name = syms[i][2] if i >= 0 and a < syms[i][0] + max(syms[i][1], 1) else '?'
    d[name] += c
for k, v in d.most_common(25):
    print(v, k)
print(sum(d.values()), 'total')
