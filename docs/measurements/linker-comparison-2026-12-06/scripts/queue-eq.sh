#!/bin/bash
# After queue-extra.sh: one hold timing buster with --merge-strings --dedup-unwind (the work the other linkers do by
# default) on the small inputs whose groups ran before those rows were added to the lists.
D=$HOME/buster-fast-bench/linkers-claude
export EXCLUSIVE_OWNER=linkers-claude
export EXCLUSIVE_TITLE="Linker comparison: buster vs mold, wild, lld, GNU ld, gold, bald, radlink"
export EXCLUSIVE_LINK=https://claude.ai/code/session_01EgbxneMqqh8SLxi9beRj51
echo $$ > $D/results/queue-eq.pid
cd $D
until grep -q finished results/queue-extra.log 2>/dev/null; do sleep 20; done
~/buster-fast-bench/exclusive.sh timeout -k 5 500 ./scripts/check.sh hello_pie.eqmt hello_pie.eq1t hello_static.eqmt hello_static.eq1t sqlite_o.eqmt sqlite_o.eq1t sqlite_g.eqmt sqlite_g.eq1t
echo "check eq exit $?" >> results/queue-eq.log
echo finished >> results/queue-eq.log
