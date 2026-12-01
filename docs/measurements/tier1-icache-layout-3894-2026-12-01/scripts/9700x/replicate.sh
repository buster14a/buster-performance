#!/usr/bin/env bash
# replicate.sh: the record's perfcmp.sh (6 rounds, base then head, padding 0, its five events, ASLR on) on the record's
# executables (rec) and this workspace's relinks (mine), then the same with ASLR off (setarch -R).
. $(dirname $0)/common.sh
R=$HOME/buster-fast-bench/3824-claude-unmerge/exe
E=cycles:u,instructions:u,branch-misses:u,L1-icache-load-misses:u,L1-dcache-load-misses:u
for mode in on off; do
for r in 1 2 3 4 5 6; do for src in rec mine; do for t in base head; do
    x=$R/st-$t-s0; [ $src = mine ] && x=$W/exe/st-$t-s0
    pre=""; [ $mode = off ] && pre="setarch x86_64 -R"
    d=$(mktemp -d /dev/shm/st3894p.XXXXXX); mkdir $d/db $d/tmp
    (cd $d/db && SQLITE_TMPDIR=$d/tmp taskset -c 2 perf stat -x, -e $E -o $d/p.txt $pre $x $STOPTS s.db > /dev/null 2>&1)
    echo "aslr-$mode $src $t $(awk -F, '/^[0-9]/ { n = $3; sub(/:u$/, "", n); printf "%s=%s ", n, $1 }' $d/p.txt)"
    rm -rf $d
done; done; done; done
