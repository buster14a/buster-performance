#!/bin/bash
# gprog.sh GATE ROUNDS NAME...: benchmark-executable --only links on one lane by each compiler-NAME in turn (the
# generated programs' unwind rows: count, entries, sorted check), pinned to CPU 2, a hold of the lock a run.
cd ~/buster-fast-bench/3453-claude-epic/eh || exit 1
gate=$1; rounds=$2; shift 2
export EXCLUSIVE_OWNER=claude-epic-3454 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3454
mkdir -p $gate /dev/shm/claude-epic-3454 && rm -f $gate/status
names=("$@")
for round in $(seq 1 $rounds); do
    for i in $(seq 0 $((${#names[@]} - 1))); do
        c=${names[$(((i + round) % ${#names[@]}))]}
        ~/buster-fast-bench/exclusive.sh timeout -k 5 240 env BUSTER_TEST_HOST_BUSY=0 taskset -c 2 ./compiler-$c benchmark-executable --only links --lanes 1 --directory /dev/shm/claude-epic-3454 > $gate/$c-$round.txt 2>&1
        echo "$c $round exit $?" >> $gate/log
    done
done
rmdir /dev/shm/claude-epic-3454 2>/dev/null
echo done > $gate/status
