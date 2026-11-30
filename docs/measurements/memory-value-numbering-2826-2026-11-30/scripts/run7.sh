#!/bin/bash
# The final pass against main's: znver5 Release builds of both, then measure-compile of speedtest1's unit and of Lua's
# build, --tier1 and +memory by each. Each step its own lock hold.
set -uo pipefail
D=$HOME/buster-fast-bench/2826-claude-qnjokv
export EXCLUSIVE_OWNER=claude-2826 EXCLUSIVE_TITLE="Memory value numbering: the restructured pass's compile cost against main's (#2826)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2826
X=$HOME/buster-fast-bench/exclusive.sh
H=3c81242b768e3f2a17ae180aee1c2600aff2b26b
cd $D
for t in base head; do
  if [ ! -d final-$t ]; then git clone -q src final-$t && (cd final-$t && git checkout -q $H); fi
  (cd final-$t && git checkout -q -- . && git status --short | grep -q . && exit 1; exit 0) || { echo "dirty $t"; exit 1; }
done
(cd final-head && git apply ../final.patch && git status --short) || { echo "patch failed"; exit 1; }
for t in base head; do
  (cd final-$t && $X timeout 1200 env BUSTER_HOST_ARCH=znver5 ./build.sh --config Release > $D/final-$t.log 2>&1) || { echo "build $t failed"; exit 1; }
  ls -la final-$t/build/compiler && final-$t/build/compiler --version > /dev/null || { echo "no compiler $t"; exit 1; }
done
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
L=$D/inputs/lua-5.4.8/src
SRCS=$(for s in lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit lua; do echo $L/$s.c; done)
mkdir -p $D/final && cd $D/final
for k in 1 2 3; do
$X timeout 500 bash -c "(cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6) > st-$k.before; taskset -c 2 $D/final-head/build/compiler measure-compile --runs 7 --variant --tier1-passes=+memory --reference $D/final-base/build/compiler --reference-option --tier1-passes=+memory -- --tier1 --lanes 1 -fno-asynchronous-unwind-tables -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$sqlite -I$D/inputs -c $D/progs/speedtest1-unity.c > st-$k.txt 2>&1; (cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6) > st-$k.after" || { echo "measure st $k failed"; exit 1; }
$X timeout 500 bash -c "(cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6) > lua-$k.before; taskset -c 2 $D/final-head/build/compiler measure-compile --runs 7 --variant --tier1-passes=+memory --reference $D/final-base/build/compiler --reference-option --tier1-passes=+memory -- --tier1 --lanes 1 -fno-asynchronous-unwind-tables -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX $SRCS -lm -ldl > lua-$k.txt 2>&1; (cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6) > lua-$k.after" || { echo "measure lua $k failed"; exit 1; }
done
echo "run7 done"
