#!/usr/bin/env bash
# #5332 round 3: Lua batch, the head layouts the first 8-arm pair left out, with two base layouts as anchors.
set -u
D=/home/david/buster-fast-bench/5332-claude/r3/perf
B=$HOME/buster-fast-bench/wf-ceiling-agy/corpora
W=/dev/shm/5332-r3-luacp2
export EXCLUSIVE_OWNER=claude-5332 EXCLUSIVE_TITLE="Wavefront #5332: Lua batch at 6 layouts (2)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5342
X=$HOME/buster-fast-bench/exclusive.sh
mkdir -p $W
mapfile -t LUA < $B/lua33.list
F=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA[@]}")
A=(); sep=0
for a in base:c8:p64 base:c24:p1040 head:c24:p64 head:c24:p1040 head:c40:p64 head:c40:p1040 base:c40:p64 base:c8:p1040; do
  IFS=: read arm c p <<< "$a"
  [ $sep -eq 1 ] && A+=(":::"); sep=1; A+=("$arm-$c-$p" "$D/${arm}CP/buster-wf-cc-$c-$p" "${F[@]}")
done
(cd $W && $X $D/wf_bench --reps 11 --raw $D/logs/lua33_cp2.raw --pair -- "${A[@]}") > $D/logs/lua33_cp2.txt 2>&1
echo "RUN lua33 cp2 exit $?"
rm -rf $W
echo ALL-DONE
