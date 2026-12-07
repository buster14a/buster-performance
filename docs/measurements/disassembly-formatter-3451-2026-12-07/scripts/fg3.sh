#!/bin/bash
# fg3.sh: the change with the memory writer inlined (d3) with the gate, built; then the formatter's gate and benchmark-x86-disassembler by
# main (dm) and by it in turn, each run on CPU 2 under the lock.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-3451 EXCLUSIVE_TITLE='disassembly formatter' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3451
[ -f compiler-d3 ] || ./mkd.sh d3 75a8ad93544e94f9e6d452107be17cd2bed01ca0 dis-final3.patch dis-gate2.patch
[ -f compiler-d3 ] || { echo build > f3.done; exit 1; }
mkdir -p f3 bd3
for round in 1 2 3 4 5 6 7; do
    for c in dm d3; do
        BUSTER_FORMAT_GATE=1 ~/buster-fast-bench/exclusive.sh taskset -c 2 ./compiler-$c test-x86-disassembler > f3/$c-$round.txt 2>&1
        echo "$c $round: $?" >> f3/status
    done
done
for round in 1 2 3 4 5; do
    for c in dm d3; do
        ~/buster-fast-bench/exclusive.sh taskset -c 2 ./compiler-$c benchmark-x86-disassembler > bd3/$c-$round.txt 2>&1; echo "$c $round: $?" >> bd3/status
    done
done
echo done > f3.done
