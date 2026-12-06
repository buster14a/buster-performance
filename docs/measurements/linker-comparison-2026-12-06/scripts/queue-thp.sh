#!/bin/bash
# One hold: scripts/thp-probe.sh.
D=$HOME/buster-fast-bench/linkers-claude
export EXCLUSIVE_OWNER=linkers-claude
export EXCLUSIVE_TITLE="Linker comparison: buster vs mold, wild, lld, GNU ld, gold, bald, radlink"
export EXCLUSIVE_LINK=https://claude.ai/code/session_01EgbxneMqqh8SLxi9beRj51
echo $$ > $D/results/queue-thp.pid
cd $D
~/buster-fast-bench/exclusive.sh timeout -k 5 300 ./scripts/thp-probe.sh
echo "thp exit $?" >> results/queue-thp.log
echo finished >> results/queue-thp.log
