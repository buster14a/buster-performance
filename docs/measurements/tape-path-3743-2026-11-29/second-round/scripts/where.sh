#!/bin/bash
# where.sh NAME EVENT PERIOD: where an event of the fused compile falls (300 compiles): by function and by stage.
W=$(cd "$(dirname "$0")" && pwd); cd "$W"
name=$1; event=$2; period=$3
perf record -q -e $event:u -c $period -o /dev/shm/3743-int-where.data ./run.sh $name --repeat 300 -o /dev/shm/3743-int-where.o > /dev/null 2>&1
echo "== $name: $event by function"
perf report -i /dev/shm/3743-int-where.data --no-children --stdio 2>/dev/null | grep -v "^#" | grep -v "^$" | head -45 | cut -c1-100
echo "== $name: $event by stage"
perf report -i /dev/shm/3743-int-where.data --no-children --stdio 2>/dev/null | grep -v "^#" | grep -v "^$" | awk '{ p = $1; sub("%", "", p); f = $NF; if (f ~ /^front_/ || f ~ /^tape_intern/ || f ~ /^tape_ident/ || f == "tape_refill" || f == "tape_cc_refill") { a += p } else if (f ~ /^tape_/) { b += p } else { c += p; } } END { printf "front %.2f%%  generator %.2f%%  other %.2f%%\n", a, b, c }'
rm -f /dev/shm/3743-int-where.data /dev/shm/3743-int-where.o
