#!/bin/bash
# small3.sh: musl's units that the tape path takes itself (by the comparison's objects' .comment), compiled by tcc,
# by the direct path and by the tape path (a process a unit, CPU 2); the tape path's user cycles by function; and the
# kernel's cycles by what asked for them (inclusive, by symbol) for the tape path, the direct path and tcc. One hold.
W=$(cd "$(dirname "$0")" && pwd); cd "$W"
CMP=~/buster-fast-bench/compare-claude-hlhm2c
if [ ! -f lists/musl-taken.names ]; then
  for f in $CMP/objects/musl/buster-tape/*.o; do readelf -p .comment $f 2>/dev/null | grep -q "buster tape" && basename $f; done > lists/musl-taken.names
fi
for k in tcc buster-direct buster-tape; do grep -F -f <(sed 's/^/-o /; s/$/$/' lists/musl-taken.names | sed 's/\$$//') lists/musl.$k | awk 'NR==FNR { want[$0] = 1; next } { if (want[$NF]) print }' lists/musl-taken.names - > lists/musl-taken.$k; done
wc -l lists/musl-taken.names lists/musl-taken.tcc lists/musl-taken.buster-direct lists/musl-taken.buster-tape
E=task-clock,cycles:u,instructions:u,branch-misses:u,cycles:k,instructions:k,page-faults
T=/tmp/3743-small3
one() { rm -rf $T && mkdir -p $T; echo "== $1 $2"; taskset -c 2 perf stat -r $3 -e $E --pre "rm -rf $T/o; mkdir -p $T/o" -- bin/runlist -C $T/o -s $T/status lists/$1.$2 2>&1 > /dev/null | grep -E "task-clock|cycles|instructions|faults|branch|elapsed" | sed 's/ *#.*//' | cut -c1-80; tail -2 $T/status 2>/dev/null | cut -c1-100; }
for k in tcc buster-direct buster-tape; do one musl-taken $k 5; done
echo "== the tape path's user cycles by function, the taken list 5 times"
rm -rf $T && mkdir -p $T/o
perf record -q -e cycles:u -c 20011 -o /dev/shm/3743-small3.data -- bash -c "for i in 1 2 3 4 5; do taskset -c 2 bin/runlist -C $T/o -s $T/status lists/musl-taken.buster-tape; done" > /dev/null 2>&1
perf report -i /dev/shm/3743-small3.data --no-children --percent-limit 0.7 --stdio --sort symbol 2>/dev/null | grep -v "^#" | grep -v "^$" | head -70
echo "== the direct path's user cycles by function, the taken list 5 times"
perf record -q -e cycles:u -c 20011 -o /dev/shm/3743-small3.data -- bash -c "for i in 1 2 3 4 5; do taskset -c 2 bin/runlist -C $T/o -s $T/status lists/musl-taken.buster-direct; done" > /dev/null 2>&1
perf report -i /dev/shm/3743-small3.data --no-children --percent-limit 1.0 --stdio --sort symbol 2>/dev/null | grep -v "^#" | grep -v "^$" | head -40
for k in buster-tape buster-direct tcc; do
  echo "== the kernel's cycles, inclusive, by symbol: $k, the taken list 3 times"
  perf record -q -g -e cycles:k -c 20011 -o /dev/shm/3743-small3.data -- bash -c "for i in 1 2 3; do taskset -c 2 bin/runlist -C $T/o -s $T/status lists/musl-taken.$k; done" > /dev/null 2>&1
  perf report -i /dev/shm/3743-small3.data --children --percent-limit 2.5 --stdio --sort symbol -g none 2>/dev/null | grep -v "^#" | grep -v "^$" | head -75
done
rm -rf $T /dev/shm/3743-small3.data
