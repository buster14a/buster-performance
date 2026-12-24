#!/bin/bash
# instructions, branches and misses in user mode of base and head at pad 0: exact enough at 10 runs each
D=$HOME/buster-fast-bench/claude-6175-sweep-97a7f6ae43a2703a; I=$D/wavefront-inputs; O=/dev/shm/claude-6175-count; mkdir -p $O
SQ=$(find -L $I -maxdepth 5 -name sqlite3.c | head -1); LU=$(find -L $I -maxdepth 6 -name lvm.c | head -1); VF=$(find -L $I -maxdepth 9 -path '*lua*' -name lparser.c | head -1)
echo "$SQ $LU $VF"
for u in "$SQ" "$LU" "$VF"; do for a in base head base head; do
  taskset -c 2 perf stat -x, -r 10 -e instructions:u,branches:u,branch-misses:u,cycles:u,instructions:k $D/$a/p0/buster-wf-cc -w -c "$u" -I$(dirname $u) -DLUA_USE_LINUX -o $O/x.o 2>&1 >/dev/null | awk -F, -v n="$(basename $u) $a" '{printf "%s%s=%s", (NR==1? n " ":" "), $3, $1} END {print ""}'
done; done; rm -r $O
