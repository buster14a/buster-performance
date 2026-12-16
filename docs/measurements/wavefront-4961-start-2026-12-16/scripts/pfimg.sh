#!/bin/bash
# usage: pfimg.sh NAME empty|stdio -> page faults inside the image and the stack: address, nearest symbol, faulting function
set -uo pipefail
D=~/buster-fast-bench/4961-session
NAME="$1"; W="${2:-empty}"
T=/dev/shm/wfs_pfi; mkdir -p $T
printf 'int x;\n' > $T/empty.c
printf '#include <stdio.h>\nint x;\n' > $T/stdio.c
B=$D/bin/$NAME-cc-p0
cd $T
perf record -q -e page-faults -c 1 -d -o $T/perf.data $B -c -w $W.c -o $T/o.o > /dev/null 2>&1
perf script -i $T/perf.data -F ip,sym,addr 2>/dev/null > $T/script.txt
nm -n --defined-only $B | awk '$2 ~ /^[bBdDrRtT]$/' > $T/nm.txt
python3 - $T/script.txt $T/nm.txt <<'PY'
import sys, bisect
syms = []
for l in open(sys.argv[2]):
    p = l.split()
    syms.append((int(p[0], 16), p[2], p[1]))
addrs = [s[0] for s in syms]
rows = []
stack = []
for l in open(sys.argv[1]):
    p = l.split()
    hx = [t for t in p if len(t) >= 6 and all(c in '0123456789abcdef' for c in t)]
    if len(hx) < 2: continue
    a = int(hx[0], 16); fn = p[-1]
    if 0x400000 <= a < 0x800000:
        i = bisect.bisect_right(addrs, a) - 1
        rows.append((a, syms[i][1], a - syms[i][0], syms[i][2], fn))
    elif a >= 0x7ffc00000000:
        stack.append((a, fn))
rows.sort()
for a, s, off, t, fn in rows:
    print(f"{a:x} {t} {s}+{off:#x} by {fn}")
top = max(a for a, _ in stack) if stack else 0
for a, fn in sorted(stack, reverse=True):
    print(f"stack top-{top - a:#x} by {fn}")
PY
nm -S --defined-only $B | grep -E " [bB] eng$| wf_cc_prebuf$"
cd /; rm -rf $T
