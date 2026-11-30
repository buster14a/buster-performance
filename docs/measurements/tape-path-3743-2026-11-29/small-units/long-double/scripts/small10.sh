#!/bin/bash
# small10.sh: the machine's free memory by block size; Lua's 33 units and all of musl's 1,355 by tcc, by this build's
# direct path and by its tape path (../tree-main), two rounds; then the musl units the tape path writes itself (by its
# objects' .comment), by the three, three rounds of three runs. A process a unit on CPU 2. One hold.
W=$(cd "$(dirname "$0")" && pwd); cd "$W"
CMP=/home/david/buster-fast-bench/compare-claude-hlhm2c/tree/build/compiler
NEW=$W/../tree-main/build/compiler
(cd ../tree-main && git log --oneline -1 && git status --short | head -12)
for c in lua musl; do for k in direct tape; do sed "s|$CMP|$NEW|" lists/$c.buster-$k > lists/$c.new-$k; done; done
E=task-clock,cycles:u,instructions:u,cycles:k,page-faults
T=/tmp/3743-small10
one() { rm -rf $T && mkdir -p $T; echo "== $1 $2"; taskset -c 2 perf stat -r $3 -e $E --pre "rm -rf $T/o; mkdir -p $T/o" -- bin/runlist -C $T/o -s $T/status lists/$1.$2 2>&1 > /dev/null | grep -E "cycles|faults|elapsed" | sed 's/ *#.*//' | cut -c1-80; echo "   written by: $(for f in $T/o/*.o; do readelf -p .comment $f 2>/dev/null | grep -o 'buster[a-z ]*' | head -1; done | sort | uniq -c | tr '\n' ' ')"; }
cat /sys/kernel/mm/transparent_hugepage/enabled /sys/kernel/mm/transparent_hugepage/defrag; tail -1 /proc/buddyinfo
for round in 1 2; do for k in tcc new-direct new-tape; do one lua $k 5; done; done
for round in 1 2; do for k in tcc new-direct new-tape; do one musl $k 2; done; done
# (the last run was the tape path's: its objects say which units it wrote)
for f in $T/o/*.o; do readelf -p .comment $f 2>/dev/null | grep -q "buster tape" && basename $f; done > lists/musl-taken3.names
for k in tcc new-direct new-tape; do awk 'NR==FNR { want[$0] = 1; next } { if (want[$NF]) print }' lists/musl-taken3.names lists/musl.$k > lists/musl-taken3.$k; done
wc -l lists/musl-taken3.names lists/musl-taken3.tcc | head -2
tail -1 /proc/buddyinfo
for round in 1 2 3; do for k in tcc new-direct new-tape; do one musl-taken3 $k 3; done; done
tail -1 /proc/buddyinfo
rm -rf $T
