#!/bin/bash
# misses.sh NAME: where the fused compile's mispredicted branches are (branch-misses:u, 300 compiles): by function
# and by source line.
W=$(cd "$(dirname "$0")" && pwd); cd "$W"
name=$1
perf record -q -e branch-misses:u -c 1009 -o /dev/shm/3743-int-miss.data ./run.sh $name --repeat 300 -o /dev/shm/3743-int-miss.o > /dev/null 2>&1
echo "== $name: mispredicted branches by function"
perf report -i /dev/shm/3743-int-miss.data --no-children --stdio 2>/dev/null | grep -v "^#" | grep -v "^$" | head -40 | cut -c1-100
echo "== $name: by stage"
perf report -i /dev/shm/3743-int-miss.data --no-children --stdio 2>/dev/null | grep -v "^#" | grep -v "^$" | awk '{ p = $1; sub("%", "", p); f = $NF; if (f ~ /^front_/ || f ~ /^tape_intern/ || f ~ /^tape_ident/ || f == "tape_refill" || f == "tape_cc_refill") { a += p } else if (f ~ /^tape_/) { b += p } else { c += p; } } END { printf "front %.2f%%  generator %.2f%%  other %.2f%%\n", a, b, c }'
echo "== $name: by source line"
perf report -i /dev/shm/3743-int-miss.data --no-children --stdio -s srcline 2>/dev/null | grep -v "^#" | grep -v "^$" | head -90 | cut -c1-100
rm -f /dev/shm/3743-int-miss.data /dev/shm/3743-int-miss.o
