#!/bin/bash
# fg2.sh: the restructured change (d2) with the gate, built; then the formatter's gate and benchmark-x86-disassembler by
# main (dm) and by it in turn, each run on CPU 2 under the lock.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-3451 EXCLUSIVE_TITLE='disassembly formatter' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3451
[ -f compiler-d2 ] || ./mkd.sh d2 75a8ad93544e94f9e6d452107be17cd2bed01ca0 dis-final2.patch dis-gate2.patch
[ -f compiler-d2 ] || { echo build > f2.done; exit 1; }
mkdir -p f2 bd2
for round in 1 2 3 4 5 6 7; do
    for c in dm d2; do
        BUSTER_FORMAT_GATE=1 ~/buster-fast-bench/exclusive.sh taskset -c 2 ./compiler-$c test-x86-disassembler > f2/$c-$round.txt 2>&1
        echo "$c $round: $?" >> f2/status
    done
done
for round in 1 2 3 4 5; do
    for c in dm d2; do
        ~/buster-fast-bench/exclusive.sh taskset -c 2 ./compiler-$c benchmark-x86-disassembler > bd2/$c-$round.txt 2>&1; echo "$c $round: $?" >> bd2/status
    done
done
echo done > f2.done
