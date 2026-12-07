#!/bin/bash
# sh4.sh: main (dm) and the change (d4), each linked at four placements of the benchmark unit's code (./build.sh shifts), then
# benchmark-x86-disassembler by each placement of each, the turn order alternating by round, each run on CPU 2 under the lock.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-3451 EXCLUSIVE_TITLE='disassembly formatter' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3451
shifts="0 64 1024 2048"
for t in dm d4; do
    [ -f shifts-$t/compiler-0 ] || (cd tree-$t && ~/buster-fast-bench/exclusive.sh timeout -k 5 1500 ./build.sh shifts --config Release "$PWD/../shifts-$t" x86_64_disassembler_benchmark.c $shifts) > shifts-$t.log 2>&1
    [ -f shifts-$t/compiler-0 ] || { echo build > sh4.done; exit 1; }
done
mkdir -p sh4
for round in 1 2 3; do
    for s in $shifts; do
        if [ $((round % 2)) = 1 ]; then order="dm d4"; else order="d4 dm"; fi
        for t in $order; do
            ~/buster-fast-bench/exclusive.sh taskset -c 2 ./shifts-$t/compiler-$s benchmark-x86-disassembler > sh4/$t-$s-$round.txt 2>&1; echo "$t $s $round: $?" >> sh4/status
        done
    done
done
echo done > sh4.done
