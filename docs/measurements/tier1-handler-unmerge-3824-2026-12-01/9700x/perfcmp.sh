#!/bin/bash
cd ~/buster-fast-bench/3824-claude-unmerge
STOPTS="--shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1"
for r in 1 2 3 4 5 6; do for t in base head; do d=$(mktemp -d /dev/shm/st3824p.XXXXXX); mkdir $d/db $d/tmp; (cd $d/db && SQLITE_TMPDIR=$d/tmp taskset -c 2 perf stat -x, -e cycles:u,instructions:u,branch-misses:u,L1-icache-load-misses:u,L1-dcache-load-misses:u -o $d/p.txt ~/buster-fast-bench/3824-claude-unmerge/exe/st-$t-s0 $STOPTS s.db > /dev/null 2>&1); echo "$t $(awk -F, "/^[0-9]/ {printf \"%s=%s \", \$3, \$1}" $d/p.txt)"; rm -rf $d; done; done
