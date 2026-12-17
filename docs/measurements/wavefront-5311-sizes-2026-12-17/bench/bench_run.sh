#!/bin/bash
# One corpus per call: bench_run.sh sqlite|rad|lua|musl|stages-sqlite|stages-rad
set -u
d=~/buster-fast-bench/5329-claude; b=$d/bin
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
K=/home/david/buster-fast-bench/4961-fable52/corpora
R=$K/rad/raddebugger/build
EX="env EXCLUSIVE_OWNER=claude-5329 EXCLUSIVE_TITLE=Wavefront-5311-sizes-perf EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5335 $HOME/buster-fast-bench/exclusive.sh timeout -k 5 500"
mkdir -p $d/res /dev/shm/c5329
case $1 in
sqlite) cd /dev/shm/c5329; args=(-c -w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$C/sqlite $C/sqlite/sqlite3.c -o /dev/shm/c5329/s.o) ;;
rad) cd $R; args=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system ../src/raddbg/raddbg_main.c -o /dev/shm/c5329/r.o) ;;
lua) mkdir -p /dev/shm/c5329/lua; cd /dev/shm/c5329/lua; args=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $(ls $K/lua-src/*.c | grep -v '/luac\.c$')) ;;
musl) mkdir -p /dev/shm/c5329/musl; cd /dev/shm/c5329/musl
  files=$(cd $d && cat musl_files.txt)
  args=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include -c $files) ;;
esac
case $1 in
stages-*) w=${1#stages-}; for arm in base new; do
    if [ $w = sqlite ]; then cd /dev/shm/c5329; $EX taskset -c 2 $b/wf_$arm --perf-stages 5 $C/sqlite/sqlite3.c /dev/shm/c5329/ps.o -w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$C/sqlite > $d/res/stages_${w}_$arm.txt 2>&1
    else cd $R; $EX taskset -c 2 $b/wf_$arm --perf-stages 5 ../src/raddbg/raddbg_main.c /dev/shm/c5329/ps.o -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system > $d/res/stages_${w}_$arm.txt 2>&1; fi
    echo "exit $?" >> $d/res/stages_${w}_$arm.txt; done ;;
*) pair=(); sep=""
  for arm in base new; do for pad in 0 1040 2080; do pair+=($sep ${arm}_$pad $b/cc_${arm}_$pad "${args[@]}"); sep=":::"; done; done
  $EX $b/wf_bench --cpu 2 --reps 31 --raw $d/res/$1.raw --pair -- "${pair[@]}" > $d/res/$1.txt 2>&1; echo "exit $?" >> $d/res/$1.txt ;;
esac
