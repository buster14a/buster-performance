#!/bin/bash
# small4.sh: Lua's units, musl's units that the first tape path took, and all of musl's, by tcc, by the comparison's
# build (its direct path and its tape path) and by this branch's build in ../tree-main (the same two), a process a
# unit on CPU 2. One hold.
W=$(cd "$(dirname "$0")" && pwd); cd "$W"
CMP=/home/david/buster-fast-bench/compare-claude-hlhm2c/tree/build/compiler
NEW=$W/../tree-main/build/compiler
(cd ../tree-main && git log --oneline -1)
for l in lua musl musl-taken; do for k in direct tape; do sed "s|$CMP|$NEW|" lists/$l.buster-$k > lists/$l.new-$k; done; done
E=task-clock,cycles:u,instructions:u,branch-misses:u,cycles:k,page-faults
T=/tmp/3743-small4
one() { rm -rf $T && mkdir -p $T; echo "== $1 $2"; taskset -c 2 perf stat -r $3 -e $E --pre "rm -rf $T/o; mkdir -p $T/o" -- bin/runlist -C $T/o -s $T/status lists/$1.$2 2>&1 > /dev/null | grep -E "task-clock|cycles|instructions|faults|branch|elapsed" | sed 's/ *#.*//' | cut -c1-80; echo "   written by: $(for f in $T/o/*.o; do readelf -p .comment $f 2>/dev/null | grep -o 'buster[a-z ]*' | head -1; done | sort | uniq -c | tr '\n' ' ')"; }
for round in 1 2; do
  for k in tcc buster-direct buster-tape new-direct new-tape; do one lua $k 5; done
done
for k in tcc buster-direct buster-tape new-direct new-tape; do one musl-taken $k 5; done
for k in tcc buster-direct buster-tape new-direct new-tape; do one musl $k 2; done
rm -rf $T
