#!/bin/bash
# bp-prof.sh BINARY NAME: a profile of BINARY's timed passes on the 9700X under the lock: cycles, instructions and
# mispredicted branches by function.
cd ~/buster-fast-bench/3703-claude-step2
b=$1; n=$2
./bp-run.sh "profile $n, cycles" perf record -q -e cycles:u -c 20011 -o $n.perf ./$b time dumps/sqlite 201 > /dev/null 2>&1
perf report -i $n.perf --stdio --no-children --sort symbol --percent-limit 0.4 2>/dev/null | grep -v "^#" | sed '/^$/d' > $n-cycles.txt
./bp-run.sh "profile $n, mispredicted branches" perf record -q -e branch-misses:u -c 2003 -o $n-bm.perf ./$b time dumps/sqlite 201 > /dev/null 2>&1
perf report -i $n-bm.perf --stdio --no-children --sort symbol --percent-limit 0.4 2>/dev/null | grep -v "^#" | sed '/^$/d' > $n-bm.txt
./bp-run.sh "profile $n, instructions" perf record -q -e instructions:u -c 50021 -o $n-in.perf ./$b time dumps/sqlite 201 > /dev/null 2>&1
perf report -i $n-in.perf --stdio --no-children --sort symbol --percent-limit 0.4 2>/dev/null | grep -v "^#" | sed '/^$/d' > $n-in.txt
