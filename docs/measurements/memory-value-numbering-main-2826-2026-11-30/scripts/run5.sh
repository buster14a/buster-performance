#!/bin/bash
# #2826 run 5 (current main 7764f117 + knobs, z-knob2): the cost's decomposition and the run time's gain over 8 placements.
set -uo pipefail
D=$HOME/buster-fast-bench/2826-claude-f6fq0o
export EXCLUSIVE_OWNER=claude-2826-f6fq0o EXCLUSIVE_TITLE="Memory value numbering: cost decomposition and run-time gain on main (#2826)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2826
X=$HOME/buster-fast-bench/exclusive.sh
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
L=$D/inputs/lua-5.4.8/src
SRCS=$(printf "$L/%s.c " lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit lua)
ST="--tier1 --lanes 1 -fno-asynchronous-unwind-tables -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$sqlite -I$D/inputs -c $D/inputs/speedtest1-unity.c"
LUA="--tier1 --lanes 1 -fno-asynchronous-unwind-tables -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX $SRCS -lm -ldl"
cd $D
$X timeout -k 5 300 ./z-knob2.link bake-tables z-knob2 || { echo bake failed; exit 1; }
./z-knob2 --version > /dev/null || { echo bad z-knob2; exit 1; }
OUT=$D/run5
mkdir -p $OUT
VA="--variant --tier1-memory-policy=0 --variant --tier1-memory-policy=1 --variant --tier1-memory-policy=4 --variant --tier1-memory-policy=8"
VB="--variant --tier1-memory-policy=0 --variant --tier1-memory-policy=2"
for k in 1 2; do
  $X timeout -k 5 600 bash -c "taskset -c 2 $D/z-knob2 measure-compile --runs 9 $VA -- $ST > $OUT/st-a-$k.txt 2>&1; echo \$? >> $OUT/st-a-$k.txt"
  $X timeout -k 5 600 bash -c "taskset -c 2 $D/z-knob2 measure-compile --runs 9 $VB -- $ST > $OUT/st-b-$k.txt 2>&1; echo \$? >> $OUT/st-b-$k.txt"
  $X timeout -k 5 600 bash -c "taskset -c 2 $D/z-knob2 measure-compile --runs 9 $VA -- $LUA > $OUT/lua-a-$k.txt 2>&1; echo \$? >> $OUT/lua-a-$k.txt"
done
$X timeout -k 5 900 bash $D/progs.sh > $D/progs.log 2>&1 || { echo "progs failed"; exit 1; }
$X timeout -k 5 600 bash -c "for w in arithmetic calls tables strings closures; do bash $D/time.sh \$w 8 r1 || exit 1; done" >> $D/time.log 2>&1 || { echo "time lua failed"; exit 1; }
for k in 1 2 3 4; do
  $X timeout -k 5 600 bash $D/time.sh sqlite 2 r$k >> $D/time.log 2>&1 || { echo "time sqlite $k failed"; exit 1; }
done
echo run5 done > $OUT/done
