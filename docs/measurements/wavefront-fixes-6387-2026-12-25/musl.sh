#!/bin/bash
# musl.sh DIR ROUNDS PLACEMENT...: counters of DIR/base and DIR/head (buster-wf-opt -O2) on musl's 1,336 units, in turn, each from fresh
# copies (buster#6387). Then a profile by function of both at the first placement.
D=$1; N=$2; shift 2
C=$D/wavefront-inputs/corpus
O=$(mktemp -d /dev/shm/claude-6318.XXXXXX); mkdir $O/obj; cd $O/obj || exit 1
python3 - $C > $O/units <<'PY'
import os,sys
r=sys.argv[1]+"/libc/musl/src"; seen=set()
for sub in ("/x86_64",""):
    for d in sorted(os.listdir(r)):
        p=r+"/"+d+sub
        if os.path.isdir(p):
            for f in sorted(os.listdir(p)):
                if f.endswith(".c") and f not in seen: seen.add(f); print(p+"/"+f)
PY
echo "$(wc -l < $O/units) units"
A=(-O2 -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include -c $(cat $O/units))
E1=cycles:u,instructions:u,branch-misses:u,cycles:k
E2=r20000048f:u,r1000001a0:u,r100001ea0:u,rc1:u
one() { # PLACEMENT ARM ROUND EVENTS
  cp $D/$2/$1/buster-wf-cc $O/cc.$2.$3
  taskset -c 2 $O/cc.$2.$3 "${A[@]}" >/dev/null 2>&1
  taskset -c 2 perf stat -x, -r 4 -e $4 $O/cc.$2.$3 "${A[@]}" 2>&1 >/dev/null | awk -F, -v p=$1 -v a=$2 -v r=$3 '{v=v" "$1} END {print p, a, r v}'
  rm $O/cc.$2.$3
}
for p in "$@"; do
  for r in $(seq $N); do
    for a in base head head base; do one $p $a $r $E1; done | sed 's/^/A /'
    for a in head base; do one $p $a $r $E2; done | sed 's/^/B /'
  done
done
if [ -n "$PROFILE" ]; then
  for a in base head; do
    cp $D/$a/$PROFILE/buster-wf-cc $O/cc.$a
    for r in $(seq 12); do taskset -c 2 perf record -q -F 25000 -e cycles:u -o $O/$a.$r.data $O/cc.$a "${A[@]}" >/dev/null 2>&1; done
    for r in $(seq 12); do perf report -i $O/$a.$r.data --stdio --no-children -F period,symbol -g none 2>/dev/null | grep -v "^#" | grep -v "^$"; done > ~/buster-fast-bench/6249-equiv/perf/profile.$PROFILE.$a.txt
  done
fi
cd /; rm -r $O
