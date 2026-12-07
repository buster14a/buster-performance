#!/bin/bash
# fg4.sh: the change whose small route takes the formatter's own arguments (d4) with the gate, built; then the formatter's gate and
# benchmark-x86-disassembler by main (dm) and by it, the turn order alternating by round, each run on CPU 2 under the lock.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-3451 EXCLUSIVE_TITLE='disassembly formatter' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3451
until test -f at.done; do sleep 5; done
[ -f compiler-d4 ] || ./mkd.sh d4 75a8ad93544e94f9e6d452107be17cd2bed01ca0 dis-final4.patch dis-gate2.patch
[ -f compiler-d4 ] || { echo build > f4.done; exit 1; }
mkdir -p f4 bd4
for round in 1 2 3 4 5 6; do
    if [ $((round % 2)) = 1 ]; then order="dm d4"; else order="d4 dm"; fi
    for c in $order; do
        BUSTER_FORMAT_GATE=1 ~/buster-fast-bench/exclusive.sh taskset -c 2 ./compiler-$c test-x86-disassembler > f4/$c-$round.txt 2>&1
        echo "$c $round: $?" >> f4/status
    done
done
for round in 1 2 3 4 5 6; do
    if [ $((round % 2)) = 1 ]; then order="dm d4"; else order="d4 dm"; fi
    for c in $order; do
        ~/buster-fast-bench/exclusive.sh taskset -c 2 ./compiler-$c benchmark-x86-disassembler > bd4/$c-$round.txt 2>&1; echo "$c $round: $?" >> bd4/status
    done
done
echo done > f4.done
