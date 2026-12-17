#!/usr/bin/env bash
# #5332: base and head at 6 layouts each: cold-section pad {8,24,40} x wf_pad {64,1040}; --perf-stages on lvm.c and sqlite3.c.
set -u
R=/home/david/buster-fast-bench/5332-claude/r2
D=$R/perf
CL=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
B=$HOME/buster-fast-bench/wf-ceiling-agy/corpora
W=/dev/shm/5332-r2-bench9
export EXCLUSIVE_OWNER=claude-5332 EXCLUSIVE_TITLE="Wavefront #5332: perf-stages at 6 layouts" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5342
X=$HOME/buster-fast-bench/exclusive.sh
mkdir -p $W
for arm in base head; do
  rm -rf $R/${arm}CP; git clone -q $R/$arm $R/${arm}CP || exit 1
  python3 $R/../coldpad.patch.py $R/${arm}CP/src/buster/compiler/c_wavefront_pp.c || exit 1
  mkdir -p $D/${arm}CP
  for c in 8 24 40; do
    (cd $R/${arm}CP && $X bash -c "set -e
      $CL -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -DWF_COLD_PAD=$c -Isrc -c tools/wavefront/wf_driver.c -o $D/${arm}CP/wf_driver-c$c.o
      for p in 64 1040; do $CL $D/base/pad-\$p.o $D/${arm}CP/wf_driver-c$c.o -o $D/${arm}CP/buster-wf-c$c-p\$p -lm; done") > $D/logs/build_cp_${arm}_c$c.txt 2>&1
    echo "BUILD $arm c$c $?"
  done
done
mapfile -t LUA < $B/lua33.list
LVM="$(printf '%s\n' "${LUA[@]}" | grep '/lvm.c$')"
for c in 8 24 40; do for p in 64 1040; do for arm in base head; do
  bin=$D/${arm}CP/buster-wf-c$c-p$p
  (cd $W && $X taskset -c 2 $bin --perf-stages 7 "$LVM" $W/l.o -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX) > $D/logs/stages8_lvm_${arm}_c${c}_p$p.txt 2>&1; echo "S8 lvm $arm $c $p $?"
  (cd $W && $X taskset -c 2 $bin --perf-stages 7 $C/sqlite/sqlite3.c $W/s.o -w -I$C/sqlite) > $D/logs/stages8_sqlite3_${arm}_c${c}_p$p.txt 2>&1; echo "S8 sqlite3 $arm $c $p $?"
done; done; done
rm -rf $W
echo ALL-DONE
