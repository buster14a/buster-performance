#!/usr/bin/env bash
# Second harness: build, then two B1 batches in random order, each its own lock hold.
cd "$HOME/buster-fast-bench/g1-leaf-01TiDLns" || exit 1
export EXCLUSIVE_OWNER=claude-g1-5701 EXCLUSIVE_TITLE="Gate 1 of #5701: leaf rows price" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5701
X="$HOME/buster-fast-bench/exclusive.sh"
"$X" ./scripts/build2.sh > logs/build2.out 2>&1; rc=$?; echo "build2 exit $rc" >> logs/queue3.out
if [ "$rc" = 0 ]; then
    "$X" ./scripts/b1r.sh 31 out/b1v2_runs.tsv 5701 > logs/b1v2.out 2>&1; echo "b1v2 batch 1 exit $?" >> logs/queue3.out
    "$X" ./scripts/b1r.sh 31 out/b1v2_runs2.tsv 5702 > logs/b1v2_2.out 2>&1; echo "b1v2 batch 2 exit $?" >> logs/queue3.out
fi
echo "queue3 done" >> logs/queue3.out
