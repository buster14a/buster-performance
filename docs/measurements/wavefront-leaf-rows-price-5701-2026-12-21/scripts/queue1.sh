#!/usr/bin/env bash
# Queue of separate lock holds; each measurement takes and releases the 9700X lock by itself.
cd "$HOME/buster-fast-bench/g1-leaf-01TiDLns" || exit 1
export EXCLUSIVE_OWNER=claude-g1-5701 EXCLUSIVE_TITLE="Gate 1 of #5701: leaf rows price" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5701
X="$HOME/buster-fast-bench/exclusive.sh"
"$X" ./scripts/b1.sh 21 out/b1_runs.tsv > logs/b1.out 2>&1; echo "b1 exit $?" >> logs/queue1.out
"$X" ./scripts/b2.sh 21 out/b2_runs.tsv 10 > logs/b2.out 2>&1; echo "b2 exit $?" >> logs/queue1.out
"$X" ./scripts/sites.sh match 300 > logs/sites_match.out 2>&1; echo "sites match exit $?" >> logs/queue1.out
"$X" ./scripts/sites.sh live 300 > logs/sites_live.out 2>&1; echo "sites live exit $?" >> logs/queue1.out
echo "queue1 done" >> logs/queue1.out
