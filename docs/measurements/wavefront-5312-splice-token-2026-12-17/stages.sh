#!/bin/bash
# perf-stages: base vs head (measured) vs headb (character constants out of wf_consume_special_rare), one hold per run.
D=~/buster-fast-bench/5312-claude
B=$D/bin
P=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
K=~/buster-fast-bench/4961-fable52/corpora
export EXCLUSIVE_OWNER=claude-5312 EXCLUSIVE_TITLE="Wavefront #5312: join splices inside tokens" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5360
X=~/buster-fast-bench/exclusive.sh
RADF="-w -O0 -g -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 -DBUILD_GIT_HASH=\"5b0d5f6\" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system"
for r in 1 2 3; do
  for v in base head headb; do
    echo "== sqlite3.c $v"
    $X timeout -k 5 120 taskset -c 2 $B/buster-wf-$v --perf-stages 5 $P/sqlite/sqlite3.c /dev/shm/5312-ps.o -w -I$P/sqlite 2>&1 | grep -E "uninstr|^(LEX|INTERN|PP) " | head -4
    echo "== raddbg_main.c $v"
    (cd $K/rad/raddebugger/build && eval $X timeout -k 5 120 taskset -c 2 $B/buster-wf-$v --perf-stages 3 ../src/raddbg/raddbg_main.c /dev/shm/5312-ps.o $RADF 2>&1 | grep -E "uninstr|^(LEX|INTERN|PP) " | head -4)
  done
done
rm -f /dev/shm/5312-ps.o
echo "== done"
