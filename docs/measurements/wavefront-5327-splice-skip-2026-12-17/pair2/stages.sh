#!/usr/bin/env bash
# --perf-stages 7 (LEX holds the skipped-group scan), main vs head, 3 interleaved rounds, CPU 2.
D=$HOME/buster-fast-bench/5327-claude/perf
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
B=$HOME/buster-fast-bench/wf-ceiling-agy/corpora
RAD=$B/rad/raddebugger; HDR=$B/rad/headers
W=/dev/shm/5327-bench
RT=/dev/shm/graft-4991/rad/raddebugger-tape-5b0d5f6; RB=$RT/raddebugger/build
# wf_gates' raddbg_main.c flags (tile gate), run from $RB
RF=(-w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system)
mkdir -p $W
echo "[pre] loadavg=$(cat /proc/loadavg)"; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 5
for round in 1 2 3; do for v in base head; do
    echo "== sqlite3.c $v round $round"
    taskset -c 2 $D/$v/buster-wf --perf-stages 7 $C/sqlite/sqlite3.c $W/ps-$v.o -w -I$C/sqlite 2>&1 | grep -E "^(Pass|STAGE|LEX|PP|SUM_STAGES)"
    echo "== raddbg_main.c $v round $round"
    (cd $RB && taskset -c 2 $D/$v/buster-wf --perf-stages 7 ../src/raddbg/raddbg_main.c $W/pr-$v.o "${RF[@]}") 2>&1 | grep -E "^(Pass|STAGE|LEX|PP|SUM_STAGES)"
done; done
cmp $W/ps-base.o $W/ps-head.o && echo "sqlite3.o identical"
cmp $W/pr-base.o $W/pr-head.o && echo "raddbg_main.o identical"
echo "[post] loadavg=$(cat /proc/loadavg)"
