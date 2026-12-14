#!/bin/bash
# variants.sh: on the 9700X, each patch of variants/ applied to the head tree in turn and built under the lock (a hold
# a build), its compiler kept as bin/NAME, the tree restored. Then, in one hold, sqlite3.c's -c -g --tape by the head
# and by each: whole processes on CPU 2, perf stat -r 5. (Each patch takes one thing out: what it cost is the head's
# instructions less the variant's.)
W=$(cd "$(dirname "$0")" && pwd)
cd "$W/head" || exit 1
for p in "$W"/variants/*.patch; do
  n=$(basename "$p" .patch)
  git apply "$p" || { echo "$n: the patch does not apply"; continue; }
  EXCLUSIVE_OWNER=claude-3743-debug EXCLUSIVE_TITLE="Tape path -g (#3743): build $n" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743 \
    timeout -k 5 900 ~/buster-fast-bench/exclusive.sh ./build.sh --config Release > "$W/build-$n.log" 2>&1
  echo "$n: build exit $?"
  cp build/compiler "$W/bin/$n"
  git apply -R "$p"
done
git status --short
cd "$W"
EXCLUSIVE_OWNER=claude-3743-debug EXCLUSIVE_TITLE="Tape path -g (#3743): sqlite3.c -g by each variant" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743 \
  timeout -k 5 900 ~/buster-fast-bench/exclusive.sh ./variants-measure.sh > results-variants.txt 2>&1
touch variants.done
