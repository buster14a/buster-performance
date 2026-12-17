#!/usr/bin/env bash
# #5332 r2: perf record of lvm.c, 300 compiles per arm; annotate wf_pp_compile_tmpl_complex_cold; one grant per arm.
set -u
D=/home/david/buster-fast-bench/5332-claude/r2/perf
B=$HOME/buster-fast-bench/wf-ceiling-agy/corpora
W=/dev/shm/5332-prof2
export EXCLUSIVE_OWNER=claude-5332 EXCLUSIVE_TITLE="Wavefront #5332: lvm profile" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5342
X=$HOME/buster-fast-bench/exclusive.sh
mkdir -p $W
LVM=$(grep '/lvm.c$' $B/lua33.list)
for v in base head; do
  $X taskset -c 2 perf record -q -e cycles:u -c 5000 -o $W/$v.data -- bash -c "for i in \$(seq 300); do $D/$v/buster-wf -c $LVM -o $W/l.o -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX; done" > $D/logs/prof2_$v.err 2>&1
  perf report -q -i $W/$v.data --comm buster-wf --sort symbol --stdio -n 2>/dev/null | head -40 > $D/logs/prof2_lvm_$v.txt
  perf annotate -i $W/$v.data --stdio -s wf_pp_compile_tmpl_complex_cold 2>/dev/null | grep -E "^ +[0-9]+\.[0-9]+" | sort -rn | head -40 > $D/logs/prof2_annot_$v.txt
  echo "PROF $v $?"
done
rm -rf $W
echo ALL-DONE
