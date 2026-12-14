#!/bin/bash
# tinyprof.sh: where a small unit's instructions go, by function: the one-function unit's loop (1,000 processes) and
# musl's units under perf record -e instructions:u, by main's harness and by the change's, each a hold of the lock.
# results/f9-prof-SET-NAME-instructions.txt.
W=$(cd "$(dirname "$0")" && pwd)
cd "$W"
R=$W/results
one() # SET NAME
{
  local d=/dev/shm/3703-front-f9-$1-$2.perf
  ./lock.sh "profile of small units ($1), $2" perf record -q -e instructions:u -c 100003 -o $d taskset -c 2 $R/f8-small-loop.sh $W/bin/direct-$2 $1 /dev/shm/3703-front-f9-$1-$2.o > $R/f9-prof-$1-$2-instructions.log 2>&1
  perf report -i $d --stdio --no-children --sort symbol --percent-limit 0.3 2>/dev/null | grep -v "^$" | grep -v "^# [^ES]" > $R/f9-prof-$1-$2-instructions.txt
  rm -f $d
}
for set in tiny musl; do for name in base7 hf8; do one $set $name & done; done
wait
touch $R/f9.done
