#!/bin/bash
# main (merge base) vs head (#5312), 9700X. One exclusive.sh hold per (unit, placement) run, as AGENTS.md says.
set -u
D=~/buster-fast-bench/5312-claude
B=$D/bin
P=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
K=~/buster-fast-bench/4961-fable52/corpora
export EXCLUSIVE_OWNER=claude-5312 EXCLUSIVE_TITLE="Wavefront #5312: join splices inside tokens" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5360
X=~/buster-fast-bench/exclusive.sh
W=/dev/shm/5312-claude
rm -rf $W; mkdir -p $W/sq $W/rad $W/lua $W/musl
sha256sum $B/*
# musl units as wf_gates collects them: a subdirectory's x86_64/*.c, then its *.c without an x86_64 version.
M=$P/libc/musl
: > $D/musl.list
for sd in $(ls -d $M/src/*/ | sort); do
  for f in $(ls $sd/x86_64/*.c 2>/dev/null | sort); do echo $f >> $D/musl.list; done
  for f in $(ls $sd*.c 2>/dev/null | sort); do b=$(basename $f); [ -e $sd/x86_64/$b ] || echo $f >> $D/musl.list; done
done
echo "musl units: $(wc -l < $D/musl.list)"
MI="-I$M/arch/x86_64 -I$M/arch/generic -I$P/musl-generated/obj/src/internal -I$M/src/include -I$M/src/internal -I$P/musl-generated/obj/include -I$M/include"
LUA=$(ls $K/lua-src/*.c | grep -v '/luac.c$' | sort)
RADF="-c -w -O0 -g -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 -DBUILD_GIT_HASH=\"5b0d5f6\" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system"
for v in base head base head; do
  echo "== perf-stages sqlite3.c $v"
  $X timeout -k 5 120 taskset -c 2 $B/buster-wf-$v --perf-stages 5 $P/sqlite/sqlite3.c $W/ps.o -w -I$P/sqlite 2>&1 | grep -E "uninstr|^(LEX|INTERN|PP|STRUCT|ENCODE) " | head -6
done
for v in base head base head; do
  echo "== perf-stages raddbg_main.c $v"
  (cd $K/rad/raddebugger/build && $X timeout -k 5 120 taskset -c 2 $B/buster-wf-$v --perf-stages 3 ../src/raddbg/raddbg_main.c $W/ps.o $(echo $RADF | sed 's/-c -w //') 2>&1 | grep -E "uninstr|^(LEX|INTERN|PP|STRUCT|ENCODE) " | head -6)
done
for pad in 64 1040 2112; do
  echo "== pair sqlite3.c pad $pad"
  (cd $W/sq && $X timeout -k 5 300 $B/wf_bench --cpu 2 --reps 31 --bytes 9507037 --pair -- base $B/cc-base-p$pad -c -w -I$P/sqlite $P/sqlite/sqlite3.c -o a.o ::: head $B/cc-head-p$pad -c -w -I$P/sqlite $P/sqlite/sqlite3.c -o b.o 2>&1 | grep -E "after itself|^pair")
  echo "== pair raddbg_main.c pad $pad"
  (cd $K/rad/raddebugger/build && eval $X timeout -k 5 300 $B/wf_bench --cpu 2 --reps 21 --pair -- base $B/cc-base-p$pad $RADF ../src/raddbg/raddbg_main.c -o $W/rad/a.o ::: head $B/cc-head-p$pad $RADF ../src/raddbg/raddbg_main.c -o $W/rad/b.o 2>&1 | grep -E "after itself|^pair")
  echo "== pair Lua 33-unit batch pad $pad"
  (cd $W/lua && $X timeout -k 5 300 $B/wf_bench --cpu 2 --reps 31 --pair -- base $B/cc-base-p$pad -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $LUA ::: head $B/cc-head-p$pad -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $LUA 2>&1 | grep -E "after itself|^pair")
  echo "== pair musl batch pad $pad"
  (cd $W/musl && $X timeout -k 5 300 $B/wf_bench --cpu 2 --reps 15 --pair -- base $B/cc-base-p$pad -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 $MI -c $(cat $D/musl.list) ::: head $B/cc-head-p$pad -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 $MI -c $(cat $D/musl.list) 2>&1 | grep -E "after itself|^pair")
done
rm -rf $W
echo "== done $(date -u)"
