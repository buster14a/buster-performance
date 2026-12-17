#!/bin/bash
d=~/buster-fast-bench/5329-claude; b=$d/bin
K=/home/david/buster-fast-bench/4961-fable52/corpora; R=$K/rad/raddebugger/build
cd $R
for arm in base new; do
  perf stat -x, -e instructions:u -r 3 taskset -c 2 $b/cc_${arm}_0 -c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system ../src/raddbg/raddbg_main.c -o /dev/shm/c5329/p.o 2>&1 | tail -1
  perf record -q -e instructions:u -c 20011 -o /dev/shm/c5329/$arm.data taskset -c 2 $b/wf_$arm -c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system ../src/raddbg/raddbg_main.c -o /dev/shm/c5329/p.o
  perf report -q -i /dev/shm/c5329/$arm.data --sort symbol --stdio -n 2>/dev/null | head -40 > $d/res/prof_$arm.txt
done
rm -f /dev/shm/c5329/*.data
