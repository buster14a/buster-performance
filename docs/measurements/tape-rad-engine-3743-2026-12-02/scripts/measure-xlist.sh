#!/usr/bin/env bash
# The synthetic X-list unit (four uses of a 750-entry list) and the same unit without the uses, by #3947's tree:
# counters over 40 runs each, the difference being the lists' cost.
cd ~/buster-fast-bench/3743-claude-rad/xlist
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
compiler=${1:-../dname0/build/compiler}
{
for f in xlist xlist-none; do
    ~/buster-fast-bench/exclusive.sh taskset -c 2 perf stat -x, -r 40 -e cycles:u,instructions:u,branch-misses:u -o perf-$f.txt "$compiler" --tape -c -w -O0 $f.c -o /dev/shm/3743-xl.o
    echo "$f $(grep -E 'cycles:u|instructions:u|branch-misses' perf-$f.txt | cut -d, -f1 | tr '\n' ' ')"
done
echo done
} > ../measure-xlist.log 2>&1
