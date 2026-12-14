#!/bin/bash
# perfcmp.sh: user counters of base and head at three paddings, 6 rounds each, alternated; one hold of the lock.
cd ~/buster-fast-bench/3893-claude
STOPTS="--shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1"
for s in 0 4752 14784; do for r in 1 2 3 4 5 6; do for t in base head; do d=$(mktemp -d /dev/shm/st3893p.XXXXXX); mkdir $d/db $d/tmp; (cd $d/db && SQLITE_TMPDIR=$d/tmp taskset -c 2 perf stat -x, -e cycles:u,instructions:u,branch-misses:u,L1-icache-load-misses:u,L1-dcache-load-misses:u -o $d/p.txt ~/buster-fast-bench/3893-claude/exe/st-$t-s$s $STOPTS s.db > /dev/null 2>&1); echo "s$s $t $(awk -F, "/^[0-9]/ {printf \"%s=%s \", \$3, \$1}" $d/p.txt)"; rm -rf $d; done; done; done
