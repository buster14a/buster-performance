#!/usr/bin/env bash
set -u
R=/home/david/buster-fast-bench/5301-claude; D=$R/perf
LUA=/home/david/buster-fast-bench/census-5321-5287/corpora/lua-5.4.8/src
export EXCLUSIVE_OWNER=claude-5368 EXCLUSIVE_TITLE="Wavefront #5368: replay under -MD" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5368
X=$HOME/buster-fast-bench/exclusive.sh
W=/dev/shm/5368-luaprof; rm -rf $W; mkdir -p $W; cd $W
mapfile -t LU < <(ls $LUA/*.c | grep -v -e '/lua\.c$' -e '/luac\.c$')
LF=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX)
for m in plain -MD; do a=(); [ $m = -MD ] && a=(-MD)
$X timeout -k 5 300 bash -c 'for i in $(seq 1 20); do taskset -c 2 perf record -q -e cycles:u -c 20000 -o '$W'/p$i.data '$D'/q4/buster-wf-cc-p0 "$@" > /dev/null 2>&1; done; taskset -c 2 perf stat -x, -r 20 -e instructions:u,cycles:u,instructions:k,cycles:k '$D'/q4/buster-wf-cc-p0 "$@" > /dev/null 2> '$D'/logs/luastat_'$m'.txt' _ "${a[@]}" "${LF[@]}" -c "${LU[@]}"
for i in $(seq 1 20); do perf report -q -i $W/p$i.data --no-children --sort sym 2>/dev/null; done | awk '{gsub("%","",$1); s[$NF]+=$1} END {for (k in s) printf "%7.2f %s\n", s[k]/20, k}' | sort -rn | head -30 > $D/logs/luaprof_$m.txt
rm -f $W/*.data; done
rm -rf $W; echo LUAPROF-DONE
