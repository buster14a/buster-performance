#!/bin/bash
# usage: pfmap.sh NAME empty|stdio|lstrlib -> page faults classified by image segment and 64 KiB window
set -uo pipefail
D=~/buster-fast-bench/4961-session
NAME="$1"; W="${2:-empty}"
T=/dev/shm/wfs_pfm; mkdir -p $T
printf 'int x;\n' > $T/empty.c
printf '#include <stdio.h>\nint x;\n' > $T/stdio.c
B=$D/bin/$NAME-cc-p0
case $W in
  lstrlib) cd $D/corpora/lua-src; CMD="$B -c -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX lstrlib.c -o $T/o.o" ;;
  stdio) cd $T; CMD="$B -c -w stdio.c -o $T/o.o" ;;
  empty) cd $T; CMD="$B -c -w empty.c -o $T/o.o" ;;
esac
perf record -q -e page-faults -c 1 -d -o $T/perf.data $CMD > /dev/null 2>&1
perf script -i $T/perf.data -F ip,sym,addr 2>/dev/null > $T/script.txt
size -A $B | awk '$1 ~ /^\./ && $3 > 0 {printf "%s %x %x\n", $1, $3, $2}' > $T/secs.txt
echo "total faults: $(wc -l < $T/script.txt)"; head -3 $T/script.txt
python3 - $T/script.txt $T/secs.txt <<'PY'
import sys, collections
secs = []
for l in open(sys.argv[2]):
    n, a, s = l.split(); secs.append((n, int(a, 16), int(s, 16)))
cls = collections.Counter(); win = collections.defaultdict(set); other = collections.Counter(); textsym = collections.Counter()
for l in open(sys.argv[1]):
    p = l.split()
    hx = []
    rest = []
    for t in p:
        try:
            hx.append(int(t, 16)) if len(t) >= 6 and all(c in '0123456789abcdef' for c in t) else rest.append(t)
        except ValueError:
            rest.append(t)
    if len(hx) < 2: continue
    addr = hx[0]; ip = hx[1]; sym = rest[-1] if rest else '?'
    name = None
    for n, a, s in secs:
        if a <= addr < a + s:
            name = n; break
    if name is None:
        if 0x400000 <= addr < 0x800000: name = 'image-other'
        elif addr < 0x40000000: name = 'brk-heap'
        elif addr >= 0x7ffc00000000: name = 'stack/vdso'
        else: name = 'mmap'; other[addr >> 21] += 1
    cls[name] += 1
    win[name].add(addr >> 16)
    if name == '.text': textsym[sym] += 1
for n, c in cls.most_common():
    print(f"{n:14s} faults={c:4d} windows64k={len(win[n])}")
print("mmap 2MB regions:", len(other), "faults in them:", sum(other.values()))
print("text faults by faulting function:", ' '.join(f"{s}:{c}" for s, c in textsym.most_common(60)))
bysym = collections.Counter()
for l in open(sys.argv[1]):
    p = l.split()
    if p: bysym[p[-1]] += 1
print("all faults by function:", ' '.join(f"{s}:{c}" for s, c in bysym.most_common(40)))
PY
size -A $B | grep -E "^\.(text|rodata|data|bss|eh_frame|tdata|tbss|data.rel.ro)" | cat
cd /; rm -rf $T
