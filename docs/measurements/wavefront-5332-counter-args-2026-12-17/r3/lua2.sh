#!/usr/bin/env bash
# #5332 round 3: repeat the Lua batch pair twice, arms in both orders.
set -u
D=/home/david/buster-fast-bench/5332-claude/r3/perf
B=$HOME/buster-fast-bench/wf-ceiling-agy/corpora
W=/dev/shm/5332-r3-lua
export EXCLUSIVE_OWNER=claude-5332 EXCLUSIVE_TITLE="Wavefront #5332: Lua batch re-check" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5342
X=$HOME/buster-fast-bench/exclusive.sh
mkdir -p $W
mapfile -t LUA < $B/lua33.list
F=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA[@]}")
for order in "base head" "head base"; do
  A=(); sep=0
  for arm in $order; do for p in 64 1040 2112; do [ $sep -eq 1 ] && A+=(":::"); sep=1; A+=("$arm-p$p" "$D/$arm/buster-wf-cc-p$p" "${F[@]}"); done; done
  tag=${order// /_}
  (cd $W && $X $D/wf_bench --reps 15 --raw $D/logs/lua33_r_$tag.raw --pair -- "${A[@]}") > $D/logs/lua33_r_$tag.txt 2>&1
  echo "RUN lua33 $tag exit $?"
done
rm -rf $W
echo ALL-DONE
