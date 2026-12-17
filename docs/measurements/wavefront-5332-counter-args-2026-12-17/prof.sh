#!/usr/bin/env bash
# #5332: perf record of lvm.c, 300 compiles per arm, symbol-level cycles; one grant per arm.
set -u
D=/home/david/buster-fast-bench/5332-claude/perf
B=$HOME/buster-fast-bench/wf-ceiling-agy/corpora
W=/dev/shm/5332-prof
export EXCLUSIVE_OWNER=claude-5332 EXCLUSIVE_TITLE="Wavefront #5332: lvm profile" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5342
X=$HOME/buster-fast-bench/exclusive.sh
mkdir -p $W
LVM=$(grep '/lvm.c$' $B/lua33.list)
for v in base varB head; do
  $X taskset -c 2 perf record -q -e cycles:u -c 5000 -o $W/$v.data -- bash -c "for i in \$(seq 300); do $D/$v/buster-wf-p64 -c $LVM -o $W/l.o -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX; done" > $D/logs/prof_$v.err 2>&1
  perf report -q -i $W/$v.data --comm buster-wf-p64 --sort symbol --stdio -n 2>/dev/null | head -60 > $D/logs/prof_lvm_$v.txt
  echo "PROF $v $?"
done
rm -rf $W
echo ALL-DONE
