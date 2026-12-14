#!/bin/bash
# fg.sh NAME ROUNDS: builds main and the change with the gate, then the formatter's gate by each in turn, ROUNDS turns,
# each run on CPU 2 under the lock.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-3451 EXCLUSIVE_TITLE='disassembly formatter' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3451
name=$1; rounds=$2
commit=75a8ad93544e94f9e6d452107be17cd2bed01ca0
[ -f compiler-dm ] || ./mkd.sh dm $commit dis-gate.patch
[ -f compiler-dh ] || ./mkd.sh dh $commit dis-head.patch dis-gate.patch
[ -f compiler-dm ] && [ -f compiler-dh ] || { echo build > $name.done; exit 1; }
mkdir -p $name
for round in $(seq 1 $rounds); do
    for c in dm dh; do
        BUSTER_FORMAT_GATE=1 ~/buster-fast-bench/exclusive.sh taskset -c 2 ./compiler-$c test-x86-disassembler > $name/$c-$round.txt 2>&1
        echo "$c $round: $?" >> $name/status
    done
done
echo done > $name.done
