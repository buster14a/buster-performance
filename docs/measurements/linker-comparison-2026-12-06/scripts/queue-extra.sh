#!/bin/bash
# After queue-check.sh: three holds for hardware counters, the linkers' phase reports and the direct path's link.
D=$HOME/buster-fast-bench/linkers-claude
export EXCLUSIVE_OWNER=linkers-claude
export EXCLUSIVE_TITLE="Linker comparison: buster vs mold, wild, lld, GNU ld, gold, bald, radlink"
export EXCLUSIVE_LINK=https://claude.ai/code/session_01EgbxneMqqh8SLxi9beRj51
echo $$ > $D/results/queue-extra.pid
cd $D
until grep -q finished results/queue-check.log 2>/dev/null; do sleep 20; done
X=~/buster-fast-bench/exclusive.sh
$X timeout -k 5 480 bash -c './scripts/perf-one.sh sqlite_g.1t; ./scripts/perf-one.sh synth_o.1t; ./scripts/perf-one.sh synth_g.1t'
echo "perf A exit $?" >> results/queue-extra.log
$X timeout -k 5 480 bash -c './scripts/perf-one.sh synthcpp_g.1t; ./scripts/perf-one.sh buster_self.1t'
echo "perf B exit $?" >> results/queue-extra.log
mkdir -p results/direct /dev/shm/linkers-claude/direct
$X timeout -k 5 480 bash -c './scripts/phases-one.sh sqlite_g; ./scripts/phases-one.sh synth_g; ./scripts/phases-one.sh synthcpp_g; ./scripts/phases-one.sh buster_self; tree/build/compiler benchmark-link --only direct --kinds dynamic,static --directory /dev/shm/linkers-claude/direct > results/direct/benchmark-link-direct.txt 2>&1'
echo "phases exit $?" >> results/queue-extra.log
rm -rf /dev/shm/linkers-claude/direct
echo finished >> results/queue-extra.log
