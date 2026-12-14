#!/bin/bash
# run7's measurements again where it stopped: speedtest1's third and Lua's three, on its builds.
set -uo pipefail
D=$HOME/buster-fast-bench/2826-claude-qnjokv
export EXCLUSIVE_OWNER=claude-2826 EXCLUSIVE_TITLE="Memory value numbering: the restructured pass's compile cost against main's (#2826)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2826
X=$HOME/buster-fast-bench/exclusive.sh
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
L=$D/inputs/lua-5.4.8/src
SRCS=$(for s in lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit lua; do printf '%s ' $L/$s.c; done)
cd $D/final
$D/final-head/build/compiler --version > /dev/null && $D/final-base/build/compiler --version > /dev/null || { echo "no compilers"; exit 1; }
$X timeout 500 bash -c "(cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6) > st-3.before; taskset -c 2 $D/final-head/build/compiler measure-compile --runs 7 --variant --tier1-passes=+memory --reference $D/final-base/build/compiler --reference-option --tier1-passes=+memory -- --tier1 --lanes 1 -fno-asynchronous-unwind-tables -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$sqlite -I$D/inputs -c $D/progs/speedtest1-unity.c > st-3.txt 2>&1; (cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6) > st-3.after" || { echo "measure st 3 failed"; exit 1; }
for k in 1 2 3; do
$X timeout 500 bash -c "(cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6) > lua-$k.before; taskset -c 2 $D/final-head/build/compiler measure-compile --runs 7 --variant --tier1-passes=+memory --reference $D/final-base/build/compiler --reference-option --tier1-passes=+memory -- --tier1 --lanes 1 -fno-asynchronous-unwind-tables -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX $SRCS -lm -ldl > lua-$k.txt 2>&1; (cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6) > lua-$k.after" || { echo "measure lua $k failed"; exit 1; }
done
echo "run8 done"
