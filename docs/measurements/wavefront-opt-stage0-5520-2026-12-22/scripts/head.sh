#!/bin/bash
# head.sh: one hold: clang -O2 alone, with LTO, with a profile from other inputs, and with both; three placements, rotated
export LC_ALL=C; cd "$(dirname "$0")" || exit 1; o=../out/head.txt; W=/dev/shm/5520h; mkdir -p $W; echo "# head $(date -u +%FT%TZ) load $(cut -d' ' -f1-3 /proc/loadavg)" >> $o; A=(cl2 lto pgo both)
one() { local l=$1; shift; perf stat -x, -e cycles:u,instructions:u,branch-misses:u,cycles:k -o $W/st taskset -c 2 "$@" > $W/out 2>&1; local s=$?; echo "$l $s $(grep -E 'cycles|instr|branch' $W/st | cut -d, -f1 | tr '\n' ' ')$(grep -v 'TOTAL\|\.[0-9][0-9][0-9]s$' $W/out | md5sum | cut -c1-8)" >> $o; }
for ((r=0;r<9;r++)); do for p in 0 1040 2096; do for i in 0 1 2 3; do a=${A[$(((i+r)%4))]}; one "st $p $a $r" ./$a.st.$p --size 25 --verify --testset main; for s in arithmetic calls closures strings tables; do one "$s $p $a $r" ./$a.lua.$p ../$s.lua; done; done; done; done
echo "# end $(date -u +%FT%TZ)" >> $o; rm -r $W
