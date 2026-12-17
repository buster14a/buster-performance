#!/usr/bin/env bash
# #5310 / PR #5333: per-stage counters (raddbg_main.c with full flags, Lua lvm.c and lparser.c), after musl2.sh.
set -u
D=/home/david/buster-fast-bench/5328-claude/perf
B=$HOME/buster-fast-bench/wf-ceiling-agy/corpora
RAD=/dev/shm/graft-4991/rad/raddebugger-tape-5b0d5f6
W=/dev/shm/5328-bench3
export EXCLUSIVE_OWNER=claude-5310 EXCLUSIVE_TITLE="Wavefront #5310: per-stage counters" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5333
X=$HOME/buster-fast-bench/exclusive.sh
while pgrep -f musl2.sh > /dev/null; do sleep 5; done
mkdir -p $W
L=$B/lua/lua-5.4.8/src
RF=(-w -O0 -g -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system)
LF=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX)
for arm in base head; do
  (cd $RAD/raddebugger/build && $X timeout -k 5 120 taskset -c 2 $D/$arm/buster-wf --perf-stages 5 ../src/raddbg/raddbg_main.c $W/r_$arm.o "${RF[@]}") > $D/logs/stages_raddbg_main_$arm.txt 2>&1; echo "STAGES raddbg $arm exit $?"
  for u in lvm lparser; do
    (cd $W && $X timeout -k 5 60 taskset -c 2 $D/$arm/buster-wf --perf-stages 5 $L/$u.c $W/${u}_$arm.o "${LF[@]}") > $D/logs/stages_${u}_$arm.txt 2>&1; echo "STAGES $u $arm exit $?"
  done
done
rm -rf $W
echo ALL-DONE
