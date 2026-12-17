#!/usr/bin/env bash
# #5332 round 3: Lua batch at 6 layouts per arm (cold-section pad {8,24,40} x wf_pad {64,1040}), buster-wf-cc.
set -u
R=/home/david/buster-fast-bench/5332-claude/r3
D=$R/perf
CL=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
B=$HOME/buster-fast-bench/wf-ceiling-agy/corpora
W=/dev/shm/5332-r3-luacp
export EXCLUSIVE_OWNER=claude-5332 EXCLUSIVE_TITLE="Wavefront #5332: Lua batch at 6 layouts" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5342
X=$HOME/buster-fast-bench/exclusive.sh
mkdir -p $W
for arm in base head; do
  for c in 8 24 40; do
    (cd $R/${arm}CP && $X bash -c "set -e
      $CL -O3 -march=znver5 -fno-strict-aliasing -DWF_COLD_PAD=$c -Isrc -c tools/wavefront/wf_cc.c -o $D/${arm}CP/wf_cc-c$c.o
      for p in 64 1040; do $CL -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start $D/base/pad-\$p.o $D/${arm}CP/wf_cc-c$c.o -o $D/${arm}CP/buster-wf-cc-c$c-p\$p; done") > $D/logs/build_cpcc_${arm}_c$c.txt 2>&1
    echo "BUILD $arm c$c $?"
  done
done
mapfile -t LUA < $B/lua33.list
F=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA[@]}")
A=(); sep=0
for arm in base head; do for c in 8 24 40; do for p in 64 1040; do [ $sep -eq 1 ] && A+=(":::"); sep=1; A+=("$arm-c$c-p$p" "$D/${arm}CP/buster-wf-cc-c$c-p$p" "${F[@]}"); done; done; done
(cd $W && $X $D/wf_bench --reps 11 --raw $D/logs/lua33_cp.raw --pair -- "${A[@]}") > $D/logs/lua33_cp.txt 2>&1
echo "RUN lua33 cp exit $?"
for c in 8 24 40; do for p in 64 1040; do for arm in base head; do
  (cd $W && $X taskset -c 2 perf stat -x, -r 7 -e cycles:u,instructions:u $D/${arm}CP/buster-wf-cc-c$c-p$p "${F[@]}") > $D/logs/lua33_perf_${arm}_c${c}_p$p.txt 2>&1
  echo "PERF $arm c$c p$p exit $?"
done; done; done
rm -rf $W
echo ALL-DONE
