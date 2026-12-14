#!/bin/bash
# fg5.sh: the change with a writer that calls nothing (d5) with the gate, built; then the formatter's gate by main (dm) and by
# it, and benchmark-x86-disassembler by each at four placements of the benchmark unit's code, the turn order alternating by
# round, each run on CPU 2 under the lock.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-3451 EXCLUSIVE_TITLE='disassembly formatter' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3451
[ -f compiler-d5 ] || ./mkd.sh d5 75a8ad93544e94f9e6d452107be17cd2bed01ca0 dis-final5.patch dis-gate2.patch
[ -f compiler-d5 ] || { echo build > f5.done; exit 1; }
shifts="0 64 1024 2048"
[ -f shifts-d5/compiler-0 ] || (cd tree-d5 && ~/buster-fast-bench/exclusive.sh timeout -k 5 1500 ./build.sh shifts --config Release "$PWD/../shifts-d5" x86_64_disassembler_benchmark.c $shifts) > shifts-d5.log 2>&1
[ -f shifts-d5/compiler-0 ] || { echo shifts > f5.done; exit 1; }
mkdir -p f5 sh5
for round in 1 2 3 4 5 6; do
    if [ $((round % 2)) = 1 ]; then order="dm d5"; else order="d5 dm"; fi
    for c in $order; do
        BUSTER_FORMAT_GATE=1 ~/buster-fast-bench/exclusive.sh taskset -c 2 ./compiler-$c test-x86-disassembler > f5/$c-$round.txt 2>&1
        echo "$c $round: $?" >> f5/status
    done
done
for round in 1 2 3 4; do
    for s in $shifts; do
        if [ $((round % 2)) = 1 ]; then order="dm d5"; else order="d5 dm"; fi
        for t in $order; do
            ~/buster-fast-bench/exclusive.sh taskset -c 2 ./shifts-$t/compiler-$s benchmark-x86-disassembler > sh5/$t-$s-$round.txt 2>&1; echo "$t $s $round: $?" >> sh5/status
        done
    done
done
echo done > f5.done
