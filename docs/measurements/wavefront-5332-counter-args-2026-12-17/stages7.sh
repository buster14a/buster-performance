#!/usr/bin/env bash
# #5332: which change costs lvm's PP cycles? varE = main plus an unused 24-byte cold function (layout control).
set -u
R=/home/david/buster-fast-bench/5332-claude
D=$R/perf
CL=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
B=$HOME/buster-fast-bench/wf-ceiling-agy/corpora
W=/dev/shm/5332-bench8
export EXCLUSIVE_OWNER=claude-5332 EXCLUSIVE_TITLE="Wavefront #5332: perf-stages variants" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5342
X=$HOME/buster-fast-bench/exclusive.sh
mkdir -p $W
for v in varE; do
  rm -rf $R/$v; git clone -q $R/base $R/$v && (cd $R/$v && git apply $R/$v.patch) || exit 1
  mkdir -p $D/$v
  (cd $R/$v && $X bash -c "set -e
    $CL -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -Isrc -c tools/wavefront/wf_driver.c -o $D/$v/wf_driver.o
    for p in 64 1040 2112; do $CL $D/base/pad-\$p.o $D/$v/wf_driver.o -o $D/$v/buster-wf-p\$p -lm; done") > $D/logs/build_wf_$v.txt 2>&1
  echo "BUILD $v $?"
done
mapfile -t LUA < $B/lua33.list
LVM="$(printf '%s\n' "${LUA[@]}" | grep '/lvm.c$')"
for p in 64 1040 2112; do for v in varE base head varA; do
  (cd $W && $X taskset -c 2 $D/$v/buster-wf-p$p --perf-stages 7 "$LVM" $W/l.o -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX) > $D/logs/stages7_lvm_${v}_p$p.txt 2>&1; echo "S5 lvm $v $p $?"
done; done
rm -rf $W
echo ALL-DONE
