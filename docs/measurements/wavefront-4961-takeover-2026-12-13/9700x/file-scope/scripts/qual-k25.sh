#!/usr/bin/env bash
# usage: qual-k25.sh : qualifies k25 (pointer-parameter fast path) against k24 (f8bbbd890), both built by build-cc2.sh at
# three code placements; one lock per run
set -uo pipefail
W=$HOME/buster-fast-bench/wf-4961-claude
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
cd "$W" || exit 1
R=$W/results/k25
mkdir -p "$R"
H=$W/bin/k24-p
K=$W/bin/k25-p
for p in 0 1040 2096; do
  ./lock.sh "fs: build k25 p$p" 300 ./build-cc2.sh $W/bd/t-k25 $W/bin/k25-p$p $p > /dev/null 2>&1
done
echo "built"
for p in 0 1040 2096; do
  ./lock.sh "fs: k25 sqlite pair p$p" 900 ./pair-unit.sh "$R/sqlite-p$p.raw" 31 "-c -w -I$C/sqlite $C/sqlite/sqlite3.c" \
    h=${H}$p/buster-wf-cc=0 k=${K}$p/buster-wf-cc=0 > "$R/sqlite-p$p.txt" 2>&1
  ./lock.sh "fs: k25 shell pair p$p" 900 ./pair-unit.sh "$R/shell-p$p.raw" 31 "-c -w -I$C/sqlite $C/sqlite/shell.c" \
    h=${H}$p/buster-wf-cc=0 k=${K}$p/buster-wf-cc=0 > "$R/shell-p$p.txt" 2>&1
done
echo "pairs done"
for set in musl lua ctest; do
  ./lock.sh "fs: k25 batch $set" 900 ./pair-batch3.sh "$R/batch-$set.raw" 21 $set h=${H}0/buster-wf-cc k=${K}0/buster-wf-cc \
    > "$R/batch-$set.txt" 2>&1
done
echo "batches done"
./lock.sh "fs: k25 fixcmp" 900 ./fixcmp.sh ${H}0/buster-wf-cc ${K}0/buster-wf-cc "$R/fixcmp" > "$R/fixcmp.txt" 2>&1
./lock.sh "fs: k25 bvs musl" 900 ./bvs.sh ${K}0/buster-wf-cc "$R/bvs-musl" musl > "$R/bvs-musl.txt" 2>&1
./lock.sh "fs: k25 bvs syn" 900 ./bvs.sh ${K}0/buster-wf-cc "$R/bvs-syn" syn > "$R/bvs-syn.txt" 2>&1
./lock.sh "fs: k25 rad" 300 ./radmax.sh ${K}0/buster-wf-cc > "$R/rad.txt" 2>&1
echo "objects done"
CC=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
( cd "$W/bd/t-k25" && mkdir -p build && $CC -O2 -Wall -Wextra -Werror tools/wavefront/wf_gates.c -o build/wf_gates && \
  "$W/lock.sh" "fs: k25 wf_gates" 900 ./build/wf_gates ) > "$R/gates.txt" 2>&1
echo "gates done"
