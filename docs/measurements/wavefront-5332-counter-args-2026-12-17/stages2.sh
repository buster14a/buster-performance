#!/usr/bin/env bash
# #5332: second --perf-stages pass, head first, then base; one grant each.
set -u
D=/home/david/buster-fast-bench/5332-claude/perf
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
B=$HOME/buster-fast-bench/wf-ceiling-agy/corpora
W=/dev/shm/5332-bench3
export EXCLUSIVE_OWNER=claude-5332 EXCLUSIVE_TITLE="Wavefront #5332: perf-stages re-check" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5342
X=$HOME/buster-fast-bench/exclusive.sh
mkdir -p $W
mapfile -t LUA < $B/lua33.list
LVM="$(printf '%s\n' "${LUA[@]}" | grep '/lvm.c$')"
for arm in head base; do
  (cd $W && $X taskset -c 2 $D/$arm/buster-wf --perf-stages 9 $C/sqlite/sqlite3.c $W/s_$arm.o -w -I$C/sqlite) > $D/logs/stages2_sqlite3_$arm.txt 2>&1; echo "S2 sqlite3 $arm $?"
  (cd $W && $X taskset -c 2 $D/$arm/buster-wf --perf-stages 9 "$LVM" $W/l_$arm.o -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX) > $D/logs/stages2_lvm_$arm.txt 2>&1; echo "S2 lvm $arm $?"
done
rm -rf $W
echo ALL-DONE
