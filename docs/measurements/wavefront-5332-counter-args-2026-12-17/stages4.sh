#!/usr/bin/env bash
# #5332: layout control. base with pads +16 (head's front-end layout), head with pads -16 (base's layout).
set -u
R=/home/david/buster-fast-bench/5332-claude
D=$R/perf
CL=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
B=$HOME/buster-fast-bench/wf-ceiling-agy/corpora
W=/dev/shm/5332-bench5
export EXCLUSIVE_OWNER=claude-5332 EXCLUSIVE_TITLE="Wavefront #5332: perf-stages layout control" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5342
X=$HOME/buster-fast-bench/exclusive.sh
mkdir -p $W
$X bash -c "set -e
for p in 80 1056 2128; do $CL -O2 -c -DWF_PAD_BYTES=\$p $R/base/tools/wavefront/wf_pad.c -o $D/base/pad-\$p.o; $CL $D/base/pad-\$p.o $D/base/wf_driver.o -o $D/base/buster-wf-p\$p -lm; done
for p in 48 1024 2096; do $CL -O2 -c -DWF_PAD_BYTES=\$p $R/head/tools/wavefront/wf_pad.c -o $D/head/pad-\$p.o; $CL $D/head/pad-\$p.o $D/head/wf_driver.o -o $D/head/buster-wf-p\$p -lm; done" > $D/logs/build_wf_ctl.txt 2>&1
echo "BUILD $?"
mapfile -t LUA < $B/lua33.list
LVM="$(printf '%s\n' "${LUA[@]}" | grep '/lvm.c$')"
for pair in base:80 head:48 base:1056 head:1024 base:2128 head:2096; do
  arm=${pair%:*}; p=${pair#*:}
  (cd $W && $X taskset -c 2 $D/$arm/buster-wf-p$p --perf-stages 7 "$LVM" $W/l.o -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX) > $D/logs/stages4_lvm_${arm}_p$p.txt 2>&1; echo "S4 lvm $arm $p $?"
  (cd $W && $X taskset -c 2 $D/$arm/buster-wf-p$p --perf-stages 7 $C/sqlite/sqlite3.c $W/s.o -w -I$C/sqlite) > $D/logs/stages4_sqlite3_${arm}_p$p.txt 2>&1; echo "S4 sqlite3 $arm $p $?"
done
rm -rf $W
echo ALL-DONE
