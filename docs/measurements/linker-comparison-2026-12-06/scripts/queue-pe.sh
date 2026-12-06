#!/bin/bash
# One hold: the PE group again, with /MACHINE:X64 for every PE linker (the first run's radlink rows all failed
# without it).
D=$HOME/buster-fast-bench/linkers-claude
export EXCLUSIVE_OWNER=linkers-claude
export EXCLUSIVE_TITLE="Linker comparison: buster vs mold, wild, lld, GNU ld, gold, bald, radlink"
export EXCLUSIVE_LINK=https://claude.ai/code/session_01EgbxneMqqh8SLxi9beRj51
echo $$ > $D/results/queue-pe.pid
cd $D
mkdir -p results/first-pe-run
mv results/check/synth_pe_* results/time/synth_pe_* results/first-pe-run/ 2>/dev/null
~/buster-fast-bench/exclusive.sh timeout -k 5 500 ./scripts/check.sh synth_pe_o.mt synth_pe_o.1t synth_pe_g.mt synth_pe_g.1t
echo "check pe exit $?" >> results/queue-pe.log
echo finished >> results/queue-pe.log
