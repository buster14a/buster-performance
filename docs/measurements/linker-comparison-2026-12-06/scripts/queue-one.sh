#!/bin/bash
# One hold: the C++ -g lists again with one output at a time (see gen_lists.py), after the huge-page hold showed that
# buster's time on them depends on free memory, which the list's piled-up outputs had taken.
D=$HOME/buster-fast-bench/linkers-claude
export EXCLUSIVE_OWNER=linkers-claude
export EXCLUSIVE_TITLE="Linker comparison: buster vs mold, wild, lld, GNU ld, gold, bald, radlink"
export EXCLUSIVE_LINK=https://claude.ai/code/session_01EgbxneMqqh8SLxi9beRj51
echo $$ > $D/results/queue-one.pid
cd $D
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./scripts/check.sh synthcpp_g.onemt synthcpp_g.one1t edit_synthcpp_g.onemt edit_synthcpp_g.one1t
echo "check one exit $?" >> results/queue-one.log
grep -E 'MemTotal|MemFree|^Cached|Shmem:' /proc/meminfo >> results/queue-one.log
echo finished >> results/queue-one.log
