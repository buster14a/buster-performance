#!/bin/bash
# misses2.sh NAME: the fused compile's mispredicted branches by the branch itself: the branch records of samples of
# branch-misses:u (300 compiles) that carry the mispredicted flag, by the function and the source line they jump from.
W=$(cd "$(dirname "$0")" && pwd); cd "$W"
name=$1
perf record -q -e branch-misses:u -c 1009 -j any,u -o /dev/shm/3743-int-miss2.data ./run.sh $name --repeat 300 -o /dev/shm/3743-int-miss2.o > /dev/null 2>&1
echo "== $name: mispredicted branches by the function they are in"
perf report -i /dev/shm/3743-int-miss2.data --stdio -b --sort mispredict,symbol_from 2>/dev/null | grep -v "^#" | grep -v "^$" | grep " Y " | head -45 | cut -c1-110
echo "== $name: by the branch's source line"
perf report -i /dev/shm/3743-int-miss2.data --stdio -b --sort mispredict,srcline_from 2>/dev/null | grep -v "^#" | grep -v "^$" | grep " Y " | head -150 | cut -c1-110
rm -f /dev/shm/3743-int-miss2.data /dev/shm/3743-int-miss2.o
