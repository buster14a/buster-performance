#!/bin/bash
# small6.sh OLD NEW: two builds of this branch (the binaries bin/compiler-OLD and ../tree-main/build/compiler, NEW)
# on an empty unit, Lua's units and the musl units the tape path takes, with --tape, in turn; tcc beside them. One hold.
W=$(cd "$(dirname "$0")" && pwd); cd "$W"
CMP=/home/david/buster-fast-bench/compare-claude-hlhm2c/tree/build/compiler
OLD=$W/bin/compiler-$1; NEW=$W/../tree-main/build/compiler
(cd ../tree-main && git log --oneline -1)
for l in lua musl-taken; do sed "s|$CMP|$OLD|" lists/$l.buster-tape > lists/$l.old-tape; sed "s|$CMP|$NEW|" lists/$l.buster-tape > lists/$l.new-tape; done
E=task-clock,cycles:u,instructions:u,cycles:k,page-faults
T=/tmp/3743-small6
one() { rm -rf $T && mkdir -p $T; echo "== $1 $2"; taskset -c 2 perf stat -r $3 -e $E --pre "rm -rf $T/o; mkdir -p $T/o" -- bin/runlist -C $T/o -s $T/status lists/$1.$2 2>&1 > /dev/null | grep -E "cycles|faults|elapsed" | sed 's/ *#.*//' | cut -c1-80; }
tail -1 /proc/buddyinfo
mkdir -p $T/e; : > /tmp/3743-empty.c
for round in 1 2; do
  for c in "$OLD --tape" "$NEW --tape"; do echo "== an empty unit: ${c##*/}"; (cd /tmp && taskset -c 2 perf stat -r 300 -e $E -- $c -c /tmp/3743-empty.c -o /tmp/3743-empty.o 2>&1 | grep -E "cycles|faults|elapsed" | sed 's/ *#.*//' | cut -c1-80); done
  for k in tcc old-tape new-tape; do one lua $k 7; done
  for k in tcc old-tape new-tape; do one musl-taken $k 5; done
done
rm -rf $T /tmp/3743-empty.c /tmp/3743-empty.o
