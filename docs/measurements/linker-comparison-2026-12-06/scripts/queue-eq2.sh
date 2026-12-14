#!/bin/bash
# After queue-eq.sh: one hold timing buster with --merge-strings --dedup-unwind on the 512-object input without debug
# information, whose group ran before those rows were added to the lists.
D=$HOME/buster-fast-bench/linkers-claude
export EXCLUSIVE_OWNER=linkers-claude
export EXCLUSIVE_TITLE="Linker comparison: buster vs mold, wild, lld, GNU ld, gold, bald, radlink"
export EXCLUSIVE_LINK=https://claude.ai/code/session_01EgbxneMqqh8SLxi9beRj51
echo $$ > $D/results/queue-eq2.pid
cd $D
until grep -q finished results/queue-eq.log 2>/dev/null; do sleep 20; done
~/buster-fast-bench/exclusive.sh timeout -k 5 300 ./scripts/check.sh synth_o.eqmt synth_o.eq1t
echo "check eq2 exit $?" >> results/queue-eq2.log
echo finished >> results/queue-eq2.log
