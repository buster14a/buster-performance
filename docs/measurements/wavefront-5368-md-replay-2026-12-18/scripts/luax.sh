#!/usr/bin/env bash
set -u
R=/home/david/buster-fast-bench/5301-claude; D=$R/perf
LUA=/home/david/buster-fast-bench/census-5321-5287/corpora/lua-5.4.8/src
export EXCLUSIVE_OWNER=claude-5368 EXCLUSIVE_TITLE="Wavefront #5368: replay under -MD" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5368
X=$HOME/buster-fast-bench/exclusive.sh
W=/dev/shm/5368-luax; rm -rf $W; mkdir -p $W; cd $W
mapfile -t LU < <(ls $LUA/*.c | grep -v -e '/lua\.c$' -e '/luac\.c$')
LF=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX)
$X timeout -k 5 300 bash -c 'for v in "q4" "q4 -MD" "xr -MD" "xb -MD"; do set -- $v; a=$1; shift; taskset -c 2 perf stat -x, -r 30 -e instructions:u,cycles:u,cycles:k '$D'/$a/buster-wf-cc-p0 "$@" "${@:0:0}" '"${LF[*]}"' -c '"${LU[*]}"' > /dev/null 2> '$D'/logs/luax_${a}$1.txt; echo "$a $1: $(grep -v "^ " '$D'/logs/luax_${a}$1.txt | cut -d, -f1 | tr "\n" " ")"; done'
rm -rf $W
