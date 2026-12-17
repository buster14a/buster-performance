#!/bin/bash
# LEX instructions on raddbg_main.c and sqlite3.c: base, head, and head with one hunk group reverted (one hold).
D=~/buster-fast-bench/5312-claude
P=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
K=~/buster-fast-bench/4961-fable52/corpora
RADF="-w -O0 -g -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 -DBUILD_GIT_HASH=\"5b0d5f6\" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system"
cd $K/rad/raddebugger/build
for v in base head A C D E F S ALL; do
  case $v in base|head) b=$D/bin/buster-wf-$v ;; *) b=$D/v2/wf-$v ;; esac
  printf "%-5s rad " $v; eval taskset -c 2 $b --perf-stages 1 ../src/raddbg/raddbg_main.c /dev/shm/5312-v.o $RADF 2>&1 | grep -E "^LEX " | head -1
  printf "%-5s sql " $v; taskset -c 2 $b --perf-stages 1 $P/sqlite/sqlite3.c /dev/shm/5312-v.o -w -I$P/sqlite 2>&1 | grep -E "^LEX " | head -1
done
rm -f /dev/shm/5312-v.o
