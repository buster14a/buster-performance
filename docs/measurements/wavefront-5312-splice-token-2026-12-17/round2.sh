#!/bin/bash
# Round 2 (fewer instructions in the hooks): perf-stages base vs head2, and wall-time pairs, one hold per run.
D=~/buster-fast-bench/5312-claude
B=$D/bin
P=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
K=~/buster-fast-bench/4961-fable52/corpora
export EXCLUSIVE_OWNER=claude-5312 EXCLUSIVE_TITLE="Wavefront #5312: join splices inside tokens" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5360
X=~/buster-fast-bench/exclusive.sh
sha256sum $B/buster-wf-head2 $B/buster-wf-cc-head2 $B/cc-head2-*
RADF="-w -O0 -g -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 -DBUILD_GIT_HASH=\"5b0d5f6\" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system"
cd $K/rad/raddebugger/build
for r in 1 2 3; do
  for v in base head2; do
    echo "== sqlite3.c $v"
    $X timeout -k 5 120 taskset -c 2 $B/buster-wf-$v --perf-stages 5 $P/sqlite/sqlite3.c /dev/shm/5312-ps.o -w -I$P/sqlite 2>&1 | grep -E "uninstr|^(LEX|INTERN|PP) " | head -4
    echo "== raddbg_main.c $v"
    eval $X timeout -k 5 120 taskset -c 2 $B/buster-wf-$v --perf-stages 3 ../src/raddbg/raddbg_main.c /dev/shm/5312-ps.o $RADF 2>&1 | grep -E "uninstr|^(LEX|INTERN|PP) " | head -4
  done
done
for pad in 64 1040 2112; do
  echo "== pair raddbg_main.c pad $pad"
  eval $X timeout -k 5 300 $B/wf_bench --cpu 2 --reps 21 --pair -- base $B/cc-base-p$pad -c $RADF ../src/raddbg/raddbg_main.c -o /dev/shm/5312-a.o ::: head $B/cc-head2-p$pad -c $RADF ../src/raddbg/raddbg_main.c -o /dev/shm/5312-b.o 2>&1 | grep -E "after itself|^pair"
  echo "== pair sqlite3.c pad $pad"
  $X timeout -k 5 300 $B/wf_bench --cpu 2 --reps 31 --bytes 9507037 --pair -- base $B/cc-base-p$pad -c -w -I$P/sqlite $P/sqlite/sqlite3.c -o /dev/shm/5312-a.o ::: head $B/cc-head2-p$pad -c -w -I$P/sqlite $P/sqlite/sqlite3.c -o /dev/shm/5312-b.o 2>&1 | grep -E "after itself|^pair"
done
for f in sqlite3.c shell.c; do $B/buster-wf-cc-base -c -w -I$P/sqlite $P/sqlite/$f -o /dev/shm/5312-a.o; $B/buster-wf-cc-head2 -c -w -I$P/sqlite $P/sqlite/$f -o /dev/shm/5312-b.o; cmp /dev/shm/5312-a.o /dev/shm/5312-b.o && echo "$f identical"; done
rm -f /dev/shm/5312-ps.o /dev/shm/5312-a.o /dev/shm/5312-b.o
echo "== done"
