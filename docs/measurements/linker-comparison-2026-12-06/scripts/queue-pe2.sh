#!/bin/bash
# One hold: the PE group a third time, with relative object paths (radlink reads an absolute path as an option)
# and /MACHINE:X64.
D=$HOME/buster-fast-bench/linkers-claude
export EXCLUSIVE_OWNER=linkers-claude
export EXCLUSIVE_TITLE="Linker comparison: buster vs mold, wild, lld, GNU ld, gold, bald, radlink"
export EXCLUSIVE_LINK=https://claude.ai/code/session_01EgbxneMqqh8SLxi9beRj51
echo $$ > $D/results/queue-pe2.pid
cd $D
mkdir -p results/second-pe-run
mv results/check/synth_pe_* results/time/synth_pe_* results/second-pe-run/ 2>/dev/null
~/buster-fast-bench/exclusive.sh timeout -k 5 500 ./scripts/check.sh synth_pe_o.mt synth_pe_o.1t synth_pe_g.mt synth_pe_g.1t
echo "check pe exit $?" >> results/queue-pe2.log
echo finished >> results/queue-pe2.log
