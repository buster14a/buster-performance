#!/bin/bash
# #2826 run 4: the PR's build (z-prod) against main's (z-base), --tier1 and +memory, speedtest1's unit and Lua's build.
# Bakes z-prod first. Each step one lock hold.
set -uo pipefail
D=$HOME/buster-fast-bench/2826-claude-f6fq0o
export EXCLUSIVE_OWNER=claude-2826-f6fq0o EXCLUSIVE_TITLE="Memory value numbering: cheaper phases against main (#2826)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2826
X=$HOME/buster-fast-bench/exclusive.sh
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
L=$D/inputs/lua-5.4.8/src
SRCS=$(printf "$L/%s.c " lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit lua)
ST="--tier1 --lanes 1 -fno-asynchronous-unwind-tables -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$sqlite -I$D/inputs -c $D/inputs/speedtest1-unity.c"
LUA="--tier1 --lanes 1 -fno-asynchronous-unwind-tables -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX $SRCS -lm -ldl"
cd $D
$X timeout -k 5 300 ./z-prod.link bake-tables z-prod || { echo bake failed; exit 1; }
./z-prod --version > /dev/null || { echo bad z-prod; exit 1; }
OUT=$D/${OUT:-run4}
mkdir -p $OUT && cd $OUT
V="--variant --tier1-passes=+memory --reference $D/z-base --reference-option --tier1-passes=+memory --reference $D/z-base"
for k in 1 2 3; do
  $X timeout -k 5 600 bash -c "taskset -c 2 $D/z-prod measure-compile --runs 11 $V -- $ST > st-$k.txt 2>&1; echo \$? >> st-$k.txt"
  $X timeout -k 5 600 bash -c "taskset -c 2 $D/z-prod measure-compile --runs 11 $V -- $LUA > lua-$k.txt 2>&1; echo \$? >> lua-$k.txt"
done
echo run4 done > $OUT/done
