#!/usr/bin/env bash
# #5332: buster-wf at 3 wf_pad placements per arm; --perf-stages on sqlite3.c and lvm.c, one grant per run.
set -u
R=/home/david/buster-fast-bench/5332-claude
D=$R/perf
CL=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
B=$HOME/buster-fast-bench/wf-ceiling-agy/corpora
W=/dev/shm/5332-bench4
export EXCLUSIVE_OWNER=claude-5332 EXCLUSIVE_TITLE="Wavefront #5332: perf-stages at 3 placements" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5342
X=$HOME/buster-fast-bench/exclusive.sh
mkdir -p $W
for arm in base head; do
  (cd $R/$arm && $X bash -c "set -e
    $CL -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -Isrc -c tools/wavefront/wf_driver.c -o $D/$arm/wf_driver.o
    for p in 64 1040 2112; do $CL $D/$arm/pad-\$p.o $D/$arm/wf_driver.o -o $D/$arm/buster-wf-p\$p -lm; nm -n $D/$arm/buster-wf-p\$p | grep -E ' [tT] wf_pp_' > $D/$arm/nm-wf-p\$p.txt; done") > $D/logs/build_wf_$arm.txt 2>&1
  echo "BUILD $arm $?"
done
mapfile -t LUA < $B/lua33.list
LVM="$(printf '%s\n' "${LUA[@]}" | grep '/lvm.c$')"
for p in 64 1040 2112; do for arm in base head; do
  (cd $W && $X taskset -c 2 $D/$arm/buster-wf-p$p --perf-stages 7 $C/sqlite/sqlite3.c $W/s.o -w -I$C/sqlite) > $D/logs/stages3_sqlite3_${arm}_p$p.txt 2>&1; echo "S3 sqlite3 $arm $p $?"
  (cd $W && $X taskset -c 2 $D/$arm/buster-wf-p$p --perf-stages 7 "$LVM" $W/l.o -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX) > $D/logs/stages3_lvm_${arm}_p$p.txt 2>&1; echo "S3 lvm $arm $p $?"
done; done
rm -rf $W
echo ALL-DONE
