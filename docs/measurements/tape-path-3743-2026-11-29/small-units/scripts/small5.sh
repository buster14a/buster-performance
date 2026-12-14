#!/bin/bash
# small5.sh: Lua's units by tcc, by the comparison's build (direct, tape) and by this branch's build in ../tree-main
# (direct, tape), three rounds in turn, a process a unit on CPU 2; then an empty unit by each. One hold.
W=$(cd "$(dirname "$0")" && pwd); cd "$W"
CMP=/home/david/buster-fast-bench/compare-claude-hlhm2c/tree/build/compiler
NEW=$W/../tree-main/build/compiler
(cd ../tree-main && git log --oneline -1)
for l in lua musl musl-taken; do for k in direct tape; do sed "s|$CMP|$NEW|" lists/$l.buster-$k > lists/$l.new-$k; done; done
E=task-clock,cycles:u,instructions:u,branch-misses:u,cycles:k,page-faults
T=/tmp/3743-small5
one() { rm -rf $T && mkdir -p $T; echo "== $1 $2"; taskset -c 2 perf stat -r $3 -e $E --pre "rm -rf $T/o; mkdir -p $T/o" -- bin/runlist -C $T/o -s $T/status lists/$1.$2 2>&1 > /dev/null | grep -E "task-clock|cycles|instructions|faults|branch|elapsed" | sed 's/ *#.*//' | cut -c1-80; echo "   written by: $(for f in $T/o/*.o; do readelf -p .comment $f 2>/dev/null | grep -o 'buster[a-z ]*' | head -1; done | sort | uniq -c | tr '\n' ' ')"; }
tail -1 /proc/buddyinfo
for round in 1 2 3; do
  for k in tcc buster-direct new-direct new-tape; do one lua $k 7; done
done
mkdir -p $T/e; cd $T/e; : > empty.c
for c in "/usr/bin/tcc" "$NEW" "$NEW --tape"; do echo "== an empty unit: $c"; taskset -c 2 perf stat -r 300 -e $E -- $c -c empty.c -o e.o 2>&1 | grep -E "cycles|faults|elapsed" | sed 's/ *#.*//' | cut -c1-80; done
cd /; rm -rf $T
