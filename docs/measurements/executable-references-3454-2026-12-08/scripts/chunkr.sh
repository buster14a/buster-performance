#!/bin/bash
# chunkr.sh OUT NAME...: the static links (benchmark-executable --only static) by rf/compiler-NAME and its four
# shifted placements, one run each, a hold of the lock a run: does the chunks phase follow the code's placement?
cd ~/buster-fast-bench/3453-claude-epic/rf || exit 1
D=$PWD
out=$D/$1; shift
export EXCLUSIVE_OWNER=claude-epic-3454 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3454
mkdir -p "$out"; rm -f "$out/done"
work=/dev/shm/claude-epic-3454-ck
for round in 0 1; do
    for name in "$@"; do
        for shift in "" s64 s448 s1024 s2560; do
            mkdir -p $work
            ~/buster-fast-bench/exclusive.sh timeout -k 5 240 env BUSTER_TEST_HOST_BUSY=0 taskset -c 2 $D/compiler-$name$shift benchmark-executable --only static --directory $work > "$out/static-$name$shift-$round.txt" 2>&1; echo "exit $?" >> "$out/static-$name$shift-$round.txt"
            rm -rf /dev/shm/claude-epic-3454-ck
        done
    done
done
echo done > "$out/done"
