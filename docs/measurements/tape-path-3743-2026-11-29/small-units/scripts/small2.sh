#!/bin/bash
# small2.sh: Lua's and musl's units by tcc, buster's direct path and its tape path, as the comparison ran them (a
# process a unit, CPU 2), with transparent huge pages as the machine has them and off for the processes (nothp); then
# where the kernel's cycles are for Lua's list (direct and tape), by symbol. One hold.
W=$(cd "$(dirname "$0")" && pwd); cd "$W"
CMP=~/buster-fast-bench/compare-claude-hlhm2c
mkdir -p lists bin
cp -n $CMP/lists/*.tcc $CMP/lists/*.buster-tape $CMP/lists/*.buster-direct lists/ 2>/dev/null
cp -n $CMP/runlist bin/runlist 2>/dev/null; cp -n $CMP/scripts/runlist.c . 2>/dev/null
cp -n ../int/bin/nothp bin/nothp
cat /sys/kernel/mm/transparent_hugepage/enabled /sys/kernel/mm/transparent_hugepage/defrag; tail -1 /proc/buddyinfo
E=task-clock,cycles:u,instructions:u,cycles:k,instructions:k,page-faults
T=/tmp/3743-small2
one() # corpus config way rounds
{
    local pre=; [ $3 = nothp ] && pre=bin/nothp
    rm -rf $T && mkdir -p $T
    echo "== $1 $2 $3"
    taskset -c 2 perf stat -r $4 -e $E --pre "rm -rf $T/o; mkdir -p $T/o" -- $pre bin/runlist -C $T/o -s $T/status lists/$1.$2 2>&1 > /dev/null | grep -E "task-clock|cycles|instructions|faults|elapsed" | sed 's/ *#.*//' | cut -c1-80
}
for c in lua musl; do
  r=5; [ $c = musl ] && r=2
  one $c tcc asis $r
  for k in buster-direct buster-tape; do one $c $k asis $r; one $c $k nothp $r; done
done
echo "== the kernel's cycles by symbol, Lua's list 30 times"
for k in buster-direct buster-tape tcc; do
  rm -rf $T && mkdir -p $T/o
  perf record -q -e cycles:k -c 20011 -o /dev/shm/3743-small2.data -- bash -c "for i in \$(seq 30); do taskset -c 2 bin/runlist -C $T/o -s $T/status lists/lua.$k; done" > /dev/null 2>&1
  echo "-- $k"
  perf report -i /dev/shm/3743-small2.data --no-children --percent-limit 1.5 --stdio --sort symbol 2>/dev/null | grep -v "^#" | grep -v "^$" | head -32
done
rm -rf $T /dev/shm/3743-small2.data
tail -1 /proc/buddyinfo
