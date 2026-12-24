#!/bin/bash
# queue3.sh: main, the loops together (fix), and that for the allocation only (lay), six arms, one hold of the lock each.
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=claude-6298 EXCLUSIVE_TITLE="Wavefront Opt: loops together (#6298)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/6306
for p in 32 48 0; do for n in lua st rad loops; do
    ~/buster-fast-bench/exclusive.sh timeout -k 5 115 ./hold3.sh $n $p 10 main fix lay lay2=lay fix2=fix main2=main > log3.$n.$p 2>&1 < /dev/null; echo "$n $p exit $?"
done; done
echo finished
