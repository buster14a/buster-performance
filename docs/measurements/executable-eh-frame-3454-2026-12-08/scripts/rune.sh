#!/bin/bash
# rune.sh GATE ROUNDS NAME...: benchmark-executable --only unwind by each compiler in turn, ROUNDS rounds, each run a
# hold of the lock on CPU 2, the order of the compilers reversed every other round. Logs in eh/GATE/NAME-ROUND.txt.
cd ~/buster-fast-bench/3453-claude-epic/eh || exit 1
gate=$1; rounds=$2; shift 2
export EXCLUSIVE_OWNER=claude-epic-3454 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3454
mkdir -p $gate && rm -f $gate/status
names=("$@")
for round in $(seq 1 $rounds); do
    order=("${names[@]}")
    if [ $((round % 2)) -eq 0 ]; then order=(); for ((k=${#names[@]}-1; k>=0; k--)); do order+=("${names[k]}"); done; fi
    for name in "${order[@]}"; do
        ~/buster-fast-bench/exclusive.sh timeout -k 5 120 taskset -c 2 ./compiler-$name benchmark-executable --only unwind > $gate/$name-$round.txt 2>&1
        echo "$name $round exit $?" >> $gate/log
    done
done
echo done > $gate/status
