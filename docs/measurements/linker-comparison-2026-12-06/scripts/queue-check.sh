#!/bin/bash
# Holds, one after another: the RAD unit's compile, then the correctness pass, one hold per input.
D=$HOME/buster-fast-bench/linkers-claude
export EXCLUSIVE_OWNER=linkers-claude
export EXCLUSIVE_TITLE="Linker comparison: buster vs mold, wild, lld, GNU ld, gold, bald, radlink"
export EXCLUSIVE_LINK=https://claude.ai/code/session_01EgbxneMqqh8SLxi9beRj51
echo $$ > $D/results/queue-check.pid
cd $D
~/buster-fast-bench/exclusive.sh timeout -k 5 300 ./scripts/prep-rad.sh > results/prep-rad.log 2>&1
echo "prep-rad exit $?" >> results/queue-check.log
for group in "hello_pie.mt hello_pie.1t hello_static.mt hello_static.1t sqlite_o.mt sqlite_o.1t sqlite_g.mt sqlite_g.1t" \
             "synth_o.mt synth_o.1t synth_static.mt synth_static.1t" "synth_g.mt synth_g.1t edit_synth_g.mt edit_synth_g.1t" \
             "synthcpp_o.mt synthcpp_o.1t" "synthcpp_g.mt" "synthcpp_g.1t" "edit_synthcpp_g.mt edit_synthcpp_g.1t" \
             "buster_self.mt buster_self.1t raddbg.mt raddbg.1t" "synth_pe_o.mt synth_pe_o.1t synth_pe_g.mt synth_pe_g.1t"; do
    case $group in
        *synthcpp*) until [ -f inputs/synthcpp.ready ]; do sleep 10; done ;;
    esac
    ~/buster-fast-bench/exclusive.sh timeout -k 5 500 ./scripts/check.sh $group >> results/queue-check.log 2>&1
    echo "check [$group] exit $?" >> results/queue-check.log
done
echo finished >> results/queue-check.log
