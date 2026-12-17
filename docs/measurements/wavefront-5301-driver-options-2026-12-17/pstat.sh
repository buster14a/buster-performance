#!/usr/bin/env bash
# #5301 / PR #5336: whole-process counters of buster-wf-cc on the hello unit, base vs head, one grant per arm.
set -u
D=/home/david/buster-fast-bench/5301-claude/perf
W=/dev/shm/5301-pstat
export EXCLUSIVE_OWNER=claude-5301 EXCLUSIVE_TITLE="Wavefront #5301: main vs head timing" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5336
X=$HOME/buster-fast-bench/exclusive.sh
mkdir -p $W && cd $W
printf '#include <stdio.h>\nint main(void) { puts("hello"); return 0; }\n' > hello.c
for arm in base head; do for p in 0 1040; do
    $X timeout -k 5 300 taskset -c 2 perf stat -x, -r 200 -e instructions:u,instructions:k,cycles:u,cycles:k,page-faults $D/$arm/buster-wf-cc-p$p -c hello.c -o $W/h.o > /dev/null 2> $D/logs/pstat_${arm}_p$p.txt
    echo "PSTAT $arm p$p exit $?"
done; done
for arm in base head; do
    $X timeout -k 5 300 taskset -c 2 perf stat -x, -r 200 -e instructions:u,instructions:k,cycles:u,cycles:k,page-faults $D/head/buster-wf-cc-p0 -c -MD hello.c -o $W/h.o > /dev/null 2> $D/logs/pstat_headMD_p0.txt
    echo "PSTAT headMD exit $?"; break
done
rm -rf $W
echo ALL-DONE
