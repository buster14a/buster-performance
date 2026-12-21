#!/bin/bash
# usage: pair.sh PAD [REPS]   wf_bench --pair on sqlite3.c: base, head and a second copy of the base (same).
set -uo pipefail
D=~/buster-fast-bench/5672-claude
P="$1"; R="${2:-31}"
T=/dev/shm/wf5672_pair; mkdir -p $T
S=$D/corpus
echo "== pair pad=$P reps=$R $(date -u +%FT%TZ) load: $(cat /proc/loadavg)"
ps -eo pcpu,psr,comm --sort=-pcpu | head -4
for name in base head same; do
    $D/bin/$name-cc-p$P -c -w -I$S $S/sqlite3.c -o $T/$name.o || { echo "FAILED $name"; exit 1; }
done
cmp $T/base.o $T/head.o && echo "objects identical: $(sha256sum < $T/base.o | cut -c1-16)"
$D/bin/wf_bench --reps $R --bytes 9507037 --raw $D/raw/pair-p$P.raw --pair -- base $D/bin/base-cc-p$P -c -w -I$S $S/sqlite3.c -o $T/base.o ::: head $D/bin/head-cc-p$P -c -w -I$S $S/sqlite3.c -o $T/head.o ::: same $D/bin/same-cc-p$P -c -w -I$S $S/sqlite3.c -o $T/same.o
EV=cycles:u,cycles:k,page-faults,instructions:u,instructions:k,branch-misses:u
for name in base head same base; do
    out=$(taskset -c 2 perf stat -r 15 -x, -e $EV $D/bin/$name-cc-p$P -c -w -I$S $S/sqlite3.c -o $T/$name.o 2>&1)
    echo "counters arm=$name $(echo "$out" | awk -F, '{ if ($3 ~ /page-faults/) printf "%s=%.1f ", $3, $1; else printf "%s=%.4fM ", $3, $1/1e6 }')"
done
echo "== end load: $(cat /proc/loadavg)"
rm -rf $T
