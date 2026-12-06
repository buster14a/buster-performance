#!/usr/bin/env python3
# mkinsn.py TRACE.t32 LINK OUT-PREFIX: for opsim: OUT-PREFIX.syms (nm -S -n of LINK's functions) and OUT-PREFIX.insn
# ("address length" of every instruction of each function the trace enters, from objdump's disassembly).
import subprocess, sys, bisect
import numpy as np
trace_path, link, out = sys.argv[1:4]
count = int(np.fromfile(trace_path, dtype=np.uint64, count=1)[0])
trace = np.memmap(trace_path, dtype=np.uint32, mode='r', offset=8, shape=(count,))
seen = np.zeros(1 << 27, dtype=bool)   # addresses below 0x8000000, where the executable is
outside = 0
for s in range(0, count, 1 << 24):
    a = np.asarray(trace[s:s + (1 << 24)])
    low = a[a < (1 << 27)]
    outside += len(a) - len(low)
    seen[low] = True
addrs = np.nonzero(seen)[0]
syms = []
with open(out + '.syms', 'w') as f:
    for l in subprocess.run(['nm', '-S', '-n', link], capture_output=True, text=True).stdout.splitlines():
        a = l.split()
        if len(a) == 4 and a[2] in 'tTwWi':
            syms.append((int(a[0], 16), int(a[1], 16), a[3])); f.write(l + '\n')
starts = [s[0] for s in syms]
ranges = set(); nosym = 0
for a in addrs.tolist():
    i = bisect.bisect_right(starts, a) - 1
    if i >= 0 and a < syms[i][0] + max(syms[i][1], 1): ranges.add((syms[i][0], syms[i][0] + syms[i][1]))
    else: nosym += 1
ranges = sorted(ranges)
merged = []
for lo, hi in ranges:
    if merged and lo <= merged[-1][1] + 64: merged[-1][1] = max(merged[-1][1], hi)
    else: merged.append([lo, hi])
n = 0
with open(out + '.insn', 'w') as f:
    for lo, hi in merged:
        text = subprocess.run(['objdump', '-d', '--no-show-raw-insn', '--start-address=%#x' % lo, '--stop-address=%#x' % hi, link], capture_output=True, text=True).stdout
        at = []
        for l in text.splitlines():
            p = l.split(':', 1)
            if len(p) == 2 and p[0].strip() and all(c in '0123456789abcdef' for c in p[0].strip()) and l.startswith(' '): at.append(int(p[0].strip(), 16))
        at.append(hi)
        for x, y in zip(at, at[1:]):
            if 0 < y - x <= 15: f.write('%x %x\n' % (x, y - x)); n += 1
print('trace: %d instructions, %d at addresses outside the executable; %d distinct addresses, %d in no function; %d functions in %d ranges, %d instructions listed' % (count, outside, len(addrs), nosym, len(ranges), len(merged), n))
