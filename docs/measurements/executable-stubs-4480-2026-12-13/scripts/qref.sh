#!/bin/bash
# qref.sh OUT ROUNDS NAME...: benchmark-executable --only references by each rf/compiler-NAME as built, pinned to CPU 2,
# the order rotated every round, a hold of the lock a run. Logs in rf/OUT/NAME-ROUND.txt (rsum.py reads the
# placement-less ones).
cd ~/buster-fast-bench/4480-claude/rf || exit 1
gate=$1; rounds=$2; shift 2
export EXCLUSIVE_OWNER=claude-4480 EXCLUSIVE_TITLE='GitHub issue #4480' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4480
mkdir -p $gate && rm -f $gate/status
names=("$@")
for round in $(seq 1 $rounds); do
    for i in $(seq 0 $((${#names[@]} - 1))); do
        c=${names[$(((i + round) % ${#names[@]}))]}
        ~/buster-fast-bench/exclusive.sh timeout -k 5 120 env BUSTER_TEST_HOST_BUSY=0 taskset -c 2 ./compiler-$c benchmark-executable --only references > $gate/$c-$round.txt 2>&1
        echo "$c $round exit $?" >> $gate/log
    done
done
echo done > $gate/status
