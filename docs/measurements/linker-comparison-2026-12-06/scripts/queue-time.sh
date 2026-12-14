#!/bin/bash
# Holds, one after another: every timing list, then counters, phase reports and the direct path's own link.
D=$HOME/buster-fast-bench/linkers-claude
export EXCLUSIVE_OWNER=linkers-claude
export EXCLUSIVE_TITLE="Linker comparison: buster vs mold, wild, lld, GNU ld, gold, bald, radlink"
export EXCLUSIVE_LINK=https://claude.ai/code/session_01EgbxneMqqh8SLxi9beRj51
echo $$ > $D/results/queue-time.pid
cd $D
X=~/buster-fast-bench/exclusive.sh
hold() { $X timeout -k 5 "$1" "${@:2}"; echo "[$*] exit $?" >> results/queue-time.log; }
for mode in mt 1t; do
    hold 200 ./scripts/time-one.sh hello_pie.$mode 3 41 20 150
    hold 200 ./scripts/time-one.sh hello_static.$mode 3 41 20 150
    hold 200 ./scripts/time-one.sh sqlite_o.$mode 2 21 50 150
    hold 200 ./scripts/time-one.sh sqlite_g.$mode 2 21 50 150
    hold 300 ./scripts/time-one.sh synth_o.$mode 1 11 200 240
    hold 300 ./scripts/time-one.sh synth_static.$mode 1 11 200 240
    hold 300 ./scripts/time-one.sh synth_g.$mode 1 11 200 240
    hold 300 ./scripts/time-one.sh synthcpp_o.$mode 1 11 200 240
    hold 480 ./scripts/time-one.sh synthcpp_g.$mode 1 7 500 400
    hold 300 ./scripts/time-one.sh buster_self.$mode 1 9 300 240
    hold 300 ./scripts/time-one.sh raddbg.$mode 1 11 200 240
    hold 300 ./scripts/time-one.sh edit_synth_g.$mode 2 12 200 240
    hold 480 ./scripts/time-one.sh edit_synthcpp_g.$mode 2 8 500 400
    hold 300 ./scripts/time-one.sh synth_pe_o.$mode 1 11 200 240
    hold 300 ./scripts/time-one.sh synth_pe_g.$mode 1 11 200 240
done
for list in sqlite_g.1t synth_o.1t synth_g.1t synthcpp_g.1t buster_self.1t; do
    hold 480 ./scripts/perf-one.sh $list
done
for input in sqlite_g synth_g synthcpp_g buster_self; do
    hold 400 ./scripts/phases-one.sh $input
done
mkdir -p results/direct /dev/shm/linkers-claude/direct
hold 120 tree/build/compiler benchmark-link --only direct --kinds dynamic,static --directory /dev/shm/linkers-claude/direct > results/direct/benchmark-link-direct.txt 2>&1
rm -rf /dev/shm/linkers-claude/direct
echo finished >> results/queue-time.log
