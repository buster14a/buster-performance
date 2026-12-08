#!/bin/bash
# Gate gc5: gc4 again with 25 rounds, since two placements of gc4's static row of no name had ch3's median 1.8% above cb0's, inside
# the 15% that the row moves between runs of one compiler.
cd ~/buster-fast-bench/3453-claude-epic
rm -f chainc5.status

export EXCLUSIVE_OWNER=claude-epic-3453 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
cd closure
mkdir -p gate-gc5; rm -f gate-gc5.status
compilers=(cb0 ch3)
for round in $(seq 1 25); do
    for s in "" s64 s448 s1024 s2560; do
        for i in 0 1; do
            c=${compilers[$(((i + round) % 2))]}
            ~/buster-fast-bench/exclusive.sh timeout -k 5 120 env BUSTER_TEST_HOST_BUSY=0 taskset -c 2 ../compiler-$c$s benchmark-bind --functions 1 --discards 1 --blocked 1 > gate-gc5/$c$s-$round.log 2>&1
            echo "$c$s $round $?" >> gate-gc5.status
        done
    done
done
echo done >> gate-gc5.status
cd ..
echo done > chainc5.status
