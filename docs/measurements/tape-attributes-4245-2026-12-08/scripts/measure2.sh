#!/usr/bin/env bash
# measure.sh: G2 for #4245. A plain -c of sqlite3.c by base (main 24439e29) and head, the CI's sqlite options,
# 2 warm-ups each, then PAIRS alternating pairs pinned to CPU 2, perf counting user instructions and cycles.
# Run as one hold of the lock (exclusive.sh measure.sh): every compile is the same run.
set -uo pipefail
D=~/buster-fast-bench/4245-claude
C=~/buster-fast-bench/1340-codex-20261124/corpus
PAIRS=${PAIRS:-21}
A=(--predefines $C/provenance/gnu17-pinned-predefines.txt --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc
   -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include
   -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I $C/sqlite -c $C/sqlite/sqlite3.c)
mkdir -p $D/obj
{ echo "== before"; date -u; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8; } >> $D/context2.log
for w in 1 2; do for t in base head2; do taskset -c 2 $D/bin-$t "${A[@]}" -o $D/obj/$t.o > /dev/null 2>&1; done; done
for i in $(seq 1 $PAIRS); do
    order="base head2"; [ $((i % 2)) = 0 ] && order="head2 base"
    for t in $order; do
        rm -f $D/obj/bails-$t
        BUSTER_TEST_TAPE_BAILS=$D/obj/bails-$t perf stat -x, -e task-clock,cycles:u,instructions:u -o $D/obj/perf.txt -- taskset -c 2 $D/bin-$t "${A[@]}" -o $D/obj/$t.o > /dev/null 2>&1
        st=$?
        tc=$(awk -F, '$3=="task-clock"{print $1}' $D/obj/perf.txt); cy=$(awk -F, '$3~/^cycles/{print $1}' $D/obj/perf.txt); ins=$(awk -F, '$3~/^instructions/{print $1}' $D/obj/perf.txt)
        printf 'sqlite3\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "$t" "$i" "$st" "$tc" "$cy" "$ins" "$(test -s $D/obj/bails-$t && echo left || echo tape)" >> $D/results2.tsv
    done
done
cmp -s $D/obj/base.o $D/obj/head2.o && echo "same-object" > $D/objects2.txt || echo "objects-differ" > $D/objects2.txt
sha256sum $D/bin-base $D/bin-head2 $C/sqlite/sqlite3.c > $D/inputs2.sha256
{ echo "== after"; date -u; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8; } >> $D/context2.log
