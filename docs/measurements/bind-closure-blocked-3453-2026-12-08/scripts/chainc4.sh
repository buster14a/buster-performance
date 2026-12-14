#!/bin/bash
# After gate gc3: gate gc4, the rows of no name and of one name alone (--blocked 1), cb0 against ch3, nine rounds, since
# gc3's row of no name moved by 15% between runs of one compiler.
cd ~/buster-fast-bench/3453-claude-epic
rm -f chainc4.status
until [ -e chainc3.status ]; do sleep 20; done
export EXCLUSIVE_OWNER=claude-epic-3453 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
cd closure
mkdir -p gate-gc4; rm -f gate-gc4.status
compilers=(cb0 ch3)
for round in $(seq 1 9); do
    for s in "" s64 s448 s1024 s2560; do
        for i in 0 1; do
            c=${compilers[$(((i + round) % 2))]}
            ~/buster-fast-bench/exclusive.sh timeout -k 5 120 env BUSTER_TEST_HOST_BUSY=0 taskset -c 2 ../compiler-$c$s benchmark-bind --functions 1 --discards 1 --blocked 1 > gate-gc4/$c$s-$round.log 2>&1
            echo "$c$s $round $?" >> gate-gc4.status
        done
    done
done
echo done >> gate-gc4.status
cd ..
echo done > chainc4.status
