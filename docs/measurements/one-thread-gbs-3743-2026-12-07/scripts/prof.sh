#!/bin/bash
# One hold: profiles of N passes over a list by user cycles, instructions, mispredicted branches (the branch
# itself) and the kernel's cycles. usage: prof.sh LIST N
set -uo pipefail
case $1 in empty|musl*) NO_BRANCH_REPORT=1;; esac
D=~/buster-fast-bench/3743-opencode-gbs
list=$D/lists/$1.list; n=$2
cpu=${CPU:-3}
B=${COMPILER:-$D/buster/build/compiler}
out=/dev/shm/opencode-gbs; P=$D/prof; mkdir -p $P
run=($D/runset2 $list $B $n)
echo "== $1 x $n $(date -u +%FT%TZ) load $(cat /proc/loadavg)"
taskset -c $cpu perf record -q -e cycles:u -c 100003 -o $out/cyc.data -- "${run[@]}" 2>/dev/null
taskset -c $cpu perf record -q -e instructions:u -c 250007 -o $out/ins.data -- "${run[@]}" 2>/dev/null
[ -n "${NO_BRANCH_REPORT:-}" ] || taskset -c $cpu perf record -q -e branch-misses:u -c 1009 -j any,u -o $out/mis.data -- "${run[@]}" 2>/dev/null
taskset -c $cpu perf record -q -e cycles:k -c 100003 -o $out/ker.data -- "${run[@]}" 2>/dev/null
r() { perf report -i $out/$1.data --stdio --comm compiler "${@:2}" 2>/dev/null | grep -v '^#' | grep -v '^$'; }
r cyc --sort symbol > $P/$1.cycles.txt
r ins --sort symbol > $P/$1.instructions.txt
[ -n "${NO_BRANCH_REPORT:-}" ] || r mis -b --sort mispredict,symbol_from | grep ' Y ' > $P/$1.mispredicted.txt
r ker --sort symbol > $P/$1.kernel.txt
perf report -i $out/cyc.data --stdio --sort comm,dso 2>/dev/null | grep -v '^#' | grep -v '^$' | head -8
for e in cyc ins ker; do perf report -i $out/$e.data --stdio --comm compiler --sort comm 2>/dev/null | grep -E 'Event count|Samples'; done
wc -l $P/$1.*.txt
rm -f $out/*.data
echo "load $(cat /proc/loadavg)"
