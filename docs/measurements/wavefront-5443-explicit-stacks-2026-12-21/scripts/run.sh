#!/usr/bin/env bash
# Build the three trees (one lock grant each), then the paired runs. usage: run.sh OUTDIR
W=$HOME/buster-fast-bench/5443-claude
for t in base inline g5; do
  echo "== build $t $(date -u)"
  $W/lock.sh $W/build.sh $t 0 16 32 48 1040 || { echo "BUILD $t FAILED"; exit 1; }
done
$W/pair.sh $W/$1
echo RUN-DONE
