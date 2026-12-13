#!/usr/bin/env bash
# usage: qual-k24.sh : qualifies k24 (identifier hash table and the tile's second data buffer in the header text's
# huge page) against head 3fa61c2ad, both built by build-cc2.sh at three code placements; one lock per run
set -uo pipefail
W=$HOME/buster-fast-bench/wf-4961-claude
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
cd "$W" || exit 1
R=$W/results/k24
mkdir -p "$R"
H=$W/bin/h0-p
K=$W/bin/k24-p
# the gated row (wf_bench --perf-reps 5 on cold sqlite3.c), interleaved over both binaries at three placements
./lock.sh "kernel: k24 row" 1200 ./mrow.sh 3 ${H}0/buster-wf-cc ${K}0/buster-wf-cc ${H}1040/buster-wf-cc ${K}1040/buster-wf-cc \
  ${H}2096/buster-wf-cc ${K}2096/buster-wf-cc > "$R/row.txt" 2>&1
echo "row done"
# cold sqlite3.c elapsed time, paired, at each placement
for p in 0 1040 2096; do
  ./lock.sh "kernel: k24 sqlite pair p$p" 900 ./pair-unit.sh "$R/sqlite-p$p.raw" 31 "-c -w -I$C/sqlite $C/sqlite/sqlite3.c" \
    h=${H}$p/buster-wf-cc=0 k=${K}$p/buster-wf-cc=0 > "$R/sqlite-p$p.txt" 2>&1
done
echo "sqlite pairs done"
RA=$HOME/buster-fast-bench/wf-vs-tape-agy/rad/raddebugger-tape-5b0d5f6
for p in 0 1040 2096; do
  ./lock.sh "kernel: k24 shell pair p$p" 900 ./pair-unit.sh "$R/shell-p$p.raw" 31 "-c -w -I$C/sqlite $C/sqlite/shell.c" \
    h=${H}$p/buster-wf-cc=0 k=${K}$p/buster-wf-cc=0 > "$R/shell-p$p.txt" 2>&1
  ./lock.sh "kernel: k24 raddbg pair p$p" 900 ./pair-unit.sh "$R/raddbg-p$p.raw" 31 "-c -w $RA/raddbg-assets.c" \
    h=${H}$p/buster-wf-cc=0 k=${K}$p/buster-wf-cc=0 > "$R/raddbg-p$p.txt" 2>&1
done
echo "shell and raddbg pairs done"
# one-process batches, given order, and musl shuffled
for set in musl lua ctest; do
  ./lock.sh "kernel: k24 batch $set" 900 ./pair-batch3.sh "$R/batch-$set.raw" 21 $set h=${H}0/buster-wf-cc k=${K}0/buster-wf-cc \
    > "$R/batch-$set.txt" 2>&1
done
MUSL_LIST=$W/musl.shuf ./lock.sh "kernel: k24 batch musl shuffled" 900 ./pair-batch3.sh "$R/batch-musl-shuf.raw" 21 musl \
  h=${H}0/buster-wf-cc k=${K}0/buster-wf-cc > "$R/batch-musl-shuf.txt" 2>&1
echo "batches done"
# objects: 1,592 units against head, batch equals single in three orders
./lock.sh "kernel: k24 fixcmp" 900 ./fixcmp.sh ${H}0/buster-wf-cc ${K}0/buster-wf-cc "$R/fixcmp" > "$R/fixcmp.txt" 2>&1
./lock.sh "kernel: k24 bvs musl" 900 ./bvs.sh ${K}0/buster-wf-cc "$R/bvs-musl" musl > "$R/bvs-musl.txt" 2>&1
./lock.sh "kernel: k24 bvs syn" 900 ./bvs.sh ${K}0/buster-wf-cc "$R/bvs-syn" syn > "$R/bvs-syn.txt" 2>&1
echo "objects done"
# the gates, from the k24 tree
CC=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
( cd "$W/bd/t-k24" && mkdir -p build && $CC -O2 -Wall -Wextra -Werror tools/wavefront/wf_gates.c -o build/wf_gates && \
  "$W/lock.sh" "kernel: k24 wf_gates" 900 ./build/wf_gates ) > "$R/gates.txt" 2>&1
echo "gates done"
# the whole M2 table for the k24 driver at placement 0
./lock.sh "kernel: k24 m2 table" 1500 ./m2table.sh ${K}0/buster-wf-cc "$R/m2" 11 > "$R/m2.txt" 2>&1
echo "m2 done"
