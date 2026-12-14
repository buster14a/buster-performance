#!/bin/bash
# m24.sh (the takeover session): after m23, the change with the census's bindings gather masked again (buster 490ab5a7,
# one page fault fewer a compile) as pr4: G1's small units by main3, pr3 and pr4 (empty x500 and Lua's 33 units, 21
# rounds; musl, 9), then sqlite3.c's compile by every placement of main3 and pr4, 16 rounds.
set -uo pipefail
H=$HOME/buster-fast-bench/3743-claude-homes-cost
cd $H
export EXCLUSIVE_OWNER=3743-claude-4327-takeover
export EXCLUSIVE_TITLE="PR #4327 takeover: the census scan's G1 rerun"
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/4327
swap() { echo "== swap $1 $(grep -E '^(pswpin|pswpout|thp_fault_fallback|compact_stall) ' /proc/vmstat | tr '\n' ' ')"; }
until grep -q m23-done m23.log; do sleep 30; done
swap start
scripts/tree.sh pr4 490ab5a7f2ea8e0e10ccb6c5fa590ef6bbafc89e || exit 1
RW=/tmp/3743-claude-homes-cost-rt
grep -q "^pr4	" $RW/configs.tsv || printf 'pr4\tpr4\t-\n' >> $RW/configs.tsv
mkdir -p $RW/results/compile-m23-only && cp -r $RW/results/compile-m23/. $RW/results/compile-m23-only/
for corpus in empty lua; do rt/compile-faults.sh $corpus 21 main3 pr3 pr4; swap $corpus; done
rt/compile-faults.sh musl 9 main3 pr3 pr4
swap musl
scripts/sweep.sh m24 16 main3 pr4
swap sweep
echo m24-done
