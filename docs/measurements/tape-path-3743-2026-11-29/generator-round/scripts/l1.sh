#!/bin/bash
# l1.sh NAME: the compile's first-level data cache misses on loads by function and by source line (samples of
# L1-dcache-load-misses:u, one in 199, 200 compiles in a process). One hold.
W=$(cd "$(dirname "$0")" && pwd); cd "$W"
name=$1
perf record -q -e L1-dcache-load-misses:u -c 199 -o /dev/shm/3743-int-l1.data ./run.sh $name --repeat 200 -o /dev/shm/3743-int-l1.o > /dev/null 2>&1
echo "== $name: L1 data load misses by function"
perf report -i /dev/shm/3743-int-l1.data --no-children --percent-limit 0.8 --stdio 2>/dev/null | grep -v "^#" | grep -v "^$" | head -40 | cut -c1-90
echo "== $name: by source line"
perf report -i /dev/shm/3743-int-l1.data --no-children --stdio -s srcline 2>/dev/null | grep -v "^#" | grep -v "^$" | head -60 | cut -c1-90
rm -f /dev/shm/3743-int-l1.data /dev/shm/3743-int-l1.o
