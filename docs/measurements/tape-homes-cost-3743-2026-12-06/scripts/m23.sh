#!/bin/bash
# m23.sh (the takeover session): G1's small units rerun on a host not swapping, main 16319d60 against the change merged
# with it (buster 6d13c315), the census scan's remaining check. sqlite3.c's compile by every placement of both, 16
# rounds; then G1's compile (empty x500, Lua's 33 units, sqlite3.c: 21 rounds; musl: 9) by each tree's first
# placement, with page faults. /proc/vmstat's swap counters before and after each.
set -uo pipefail
H=$HOME/buster-fast-bench/3743-claude-homes-cost
cd $H
export EXCLUSIVE_OWNER=3743-claude-4327-takeover
export EXCLUSIVE_TITLE="PR #4327 takeover: the census scan's G1 rerun"
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/4327
swap() { echo "== swap $1 $(grep -E '^(pswpin|pswpout|thp_fault_fallback|compact_stall) ' /proc/vmstat | tr '\n' ' ')"; }
swap start
scripts/tree.sh main3 16319d6023668d233a8157d59a89675bdfbcddb4 || exit 1
scripts/tree.sh pr3 6d13c315c623ed3df994a361a948fd547ca2d09c || exit 1
swap trees
scripts/sweep.sh m23 16 main3 pr3
swap sweep
RW=/tmp/3743-claude-homes-cost-rt
for c in main3 pr3; do grep -q "^$c	" $RW/configs.tsv || printf '%s\t%s\t-\n' $c $c >> $RW/configs.tsv; done
for corpus in empty lua sqlite; do rt/compile-faults.sh $corpus 21 main3 pr3; swap $corpus; done
rt/compile-faults.sh musl 9 main3 pr3
swap musl
echo m23-done
