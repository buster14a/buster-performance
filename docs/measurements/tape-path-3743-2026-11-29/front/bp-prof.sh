#!/bin/bash
# prof.sh NAME: counters a compile (perf stat on a process of 33 compiles less one of 1, over 32), the clock's split
# (the build NAME-clock), whole processes, and profiles by function and line
W=$(cd "$(dirname "$0")" && pwd)
cd "$W"
name=$1
E=cycles:u,instructions:u,branch-misses:u,cycles:k
one=$(WRAP="perf stat -x, -r 5 -e $E" ./run.sh $name --repeat 1 2>&1 >/dev/null | grep -E "cycles|instructions|branch" | cut -d, -f1,3 | tr '\n' ' ')
many=$(WRAP="perf stat -x, -r 5 -e $E" ./run.sh $name --repeat 33 2>&1 >/dev/null | grep -E "cycles|instructions|branch" | cut -d, -f1,3 | tr '\n' ' ')
echo "== $name: a compile in a process of many (33 less 1, over 32)"
echo "one: $one"; echo "many: $many"
python3 -c "
import sys
a = dict((x.split(',')[1], float(x.split(',')[0])) for x in sys.argv[1].split()); b = dict((x.split(',')[1], float(x.split(',')[0])) for x in sys.argv[2].split())
print('per compile:', ' '.join('%s %.3f M' % (k, (b[k] - a[k]) / 32e6) for k in b))" "$one" "$many"
./run.sh $name --repeat 31 --summary 2>&1 | grep "best"
if [ -x bin/front-$name-clock ]; then echo "== $name: the clock"; ./run.sh $name-clock --repeat 31 --summary 2>&1 | grep clock; fi
echo "== $name: whole processes, 30 runs"
WRAP="perf stat -r 30 -e task-clock,cycles:u,instructions:u,branch-misses:u,cycles:k,page-faults" ./run.sh $name 2>&1 | grep -E "task-clock|cycles|instructions|branch|faults|elapsed"
[ -n "$NOPROFILE" ] && exit 0
echo "== $name: profile by function"
perf record -q -e cycles:u -c 100003 -o /dev/shm/3743-front-$name.data ./run.sh $name --repeat 300 > /dev/null 2>&1
perf report -i /dev/shm/3743-front-$name.data --no-children --percent-limit 0.6 --stdio 2>/dev/null | grep -v "^#" | grep -v "^$" | head -40
echo "== $name: profile by line"
perf report -i /dev/shm/3743-front-$name.data --no-children --sort srcline --percent-limit 0.35 --stdio 2>/dev/null | grep -v "^#" | grep -v "^$" | head -90
echo "== $name: mispredicted branches by line"
perf record -q -e branch-misses:u -c 2003 -o /dev/shm/3743-front-$name.br.data ./run.sh $name --repeat 100 > /dev/null 2>&1
perf report -i /dev/shm/3743-front-$name.br.data --no-children --sort srcline --percent-limit 1.2 --stdio 2>/dev/null | grep -v "^#" | grep -v "^$" | head -40
rm -f /dev/shm/3743-front-$name.data /dev/shm/3743-front-$name.br.data
