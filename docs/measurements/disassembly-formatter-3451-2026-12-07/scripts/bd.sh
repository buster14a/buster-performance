#!/bin/bash
# bd.sh: benchmark-x86-disassembler by main (dm) and the change (df) in turn, 3 rounds, each run on CPU 2 under the lock.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-3451 EXCLUSIVE_TITLE='disassembly formatter' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3451
mkdir -p bd
for round in 1 2 3; do
    for c in dm df; do
        ~/buster-fast-bench/exclusive.sh taskset -c 2 ./compiler-$c benchmark-x86-disassembler > bd/$c-$round.txt 2>&1; echo "$c $round: $?" >> bd/status
    done
done
echo done > bd.done
