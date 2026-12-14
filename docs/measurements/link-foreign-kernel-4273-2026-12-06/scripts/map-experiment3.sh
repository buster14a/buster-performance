#!/bin/bash
# One hold: link-foreign --time of INPUT's default-lanes line from lists/b with compiler-head-abc3, for the output
# mapped (BUSTER_TEST_OUTPUT_MAP=1) and written (=0), over a new file and over the last output, on 1, 2, 4 and 8 lanes,
# REPEAT times each in turn. One line a run: state map lanes total_ms chunks_ms finish_ms.
D=$HOME/buster-fast-bench/4273-opencode
cd $D
input=$1; repeat=$2
mkdir -p results/map3 /dev/shm/4273-opencode/$input
line=$(grep -P "^headab\t" lists/b/$input.mt.list)
IFS=$'\t' read -r -a f <<< "$line"
args=("${f[@]:5}")
out=/dev/shm/4273-opencode/$input/one.out
{
date -Is; cat /proc/loadavg; grep -E 'MemFree|Shmem:' /proc/meminfo
for round in $(seq $repeat); do
for lanes in 1 2 4 8; do
for map in 0 1; do
for state in new old; do
    [ $state = new ] && rm -f $out
    [ $state = old ] && [ ! -e $out ] && BUSTER_TEST_OUTPUT_MAP=0 bin/compiler-head-abc3 link-foreign --lanes 8 "${args[@]}" > /dev/null 2>&1
    pin=(); [ $lanes = 1 ] && pin=(taskset -c 2)
    report=$(BUSTER_TEST_OUTPUT_MAP=$map "${pin[@]}" bin/compiler-head-abc3 link-foreign --lanes $lanes --time "${args[@]}" 2>&1)
    total=$(echo "$report" | sed -n 's/^link-foreign: \([0-9.]*\) ms.*/\1/p')
    chunks=$(echo "$report" | sed -n 's/.* chunks \([0-9.]*\) finish.*/\1/p')
    finish=$(echo "$report" | sed -n 's/.* finish \([0-9.]*\).*/\1/p')
    echo "$state $map $lanes $total $chunks $finish"
done; done; done; done
date -Is; grep -E 'MemFree|Shmem:' /proc/meminfo
} > results/map3/$input.txt 2>&1
rm -rf /dev/shm/4273-opencode/$input
