#!/bin/bash
# miss.sh NAME: the fused compile's mispredicted branches by the generator's function and source line (a compile's
# count each), direct and indirect, from one perf record of 100 compiles.
G=~/buster-fast-bench/3743-claude/gen; W=~/buster-fast-bench/3743-claude/int
name=$1
$G/lock.sh "mispredicts $name" perf record -q -e ex_ret_brn_misp/period=1009/u -e ex_ret_brn_ind_misp/period=503/u -o /dev/shm/3743-gen-miss.data $W/run.sh $name --repeat 100 -o /dev/shm/3743-gen-miss.o > $G/results/miss-$name.log 2>&1
perf report -i /dev/shm/3743-gen-miss.data --stdio --no-children --sort symbol,srcline -n 2>/dev/null | awk '/^# Samples:/ { ev = $NF; p = (ev ~ /ind/) ? 503 : 1009 } /^ +[0-9.]+%/ && ($5 ~ /^tape_/) { printf "%s %d %s %s\n", (ev ~ /ind/) ? "ind" : "all", $2 * p / 100, $5, $6 }' > $G/results/miss-$name.txt
rm -f /dev/shm/3743-gen-miss.data /dev/shm/3743-gen-miss.o
touch $G/results/miss-$name.done
