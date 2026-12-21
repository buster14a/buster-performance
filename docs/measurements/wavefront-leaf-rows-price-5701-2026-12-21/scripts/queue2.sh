#!/usr/bin/env bash
# Second B1 batch (a separate lock hold), to pool with the first.
cd "$HOME/buster-fast-bench/g1-leaf-01TiDLns" || exit 1
export EXCLUSIVE_OWNER=claude-g1-5701 EXCLUSIVE_TITLE="Gate 1 of #5701: leaf rows price" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5701
X="$HOME/buster-fast-bench/exclusive.sh"
"$X" ./scripts/b1.sh 31 out/b1_runs2.tsv > logs/b1_2.out 2>&1; echo "b1 batch 2 exit $?" >> logs/queue2.out
echo "queue2 done" >> logs/queue2.out
