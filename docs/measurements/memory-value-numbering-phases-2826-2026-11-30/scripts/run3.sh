#!/bin/bash
# #2826 run 3: the restructured phases (scan, clear, keys) against the old ones, in one executable (z-exp3: policy bits
# 64 old scan, 128 old clear, 256 old keys), speedtest1's unit and Lua's build; then phase reports. Each step one hold.
set -uo pipefail
D=$HOME/buster-fast-bench/2826-claude-f6fq0o
export EXCLUSIVE_OWNER=claude-2826-f6fq0o EXCLUSIVE_TITLE="Memory value numbering: restructured phases A/B (#2826)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2826
X=$HOME/buster-fast-bench/exclusive.sh
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
L=$D/inputs/lua-5.4.8/src
SRCS=$(printf "$L/%s.c " lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit lua)
ST="--tier1 --lanes 1 -fno-asynchronous-unwind-tables -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$sqlite -I$D/inputs -c $D/inputs/speedtest1-unity.c"
LUA="--tier1 --lanes 1 -fno-asynchronous-unwind-tables -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX $SRCS -lm -ldl"
C=$D/z-exp9
OUT=$D/${OUT:-run3}
mkdir -p $OUT && cd $OUT
$C --version > /dev/null || { echo "bad compiler"; exit 1; }
VA="--variant --tier1-memory-policy=0 --variant --tier1-memory-policy=960 --variant --tier1-memory-policy=512 --reference $D/z-base --reference-option --tier1-passes=+memory"
VB="--variant --tier1-memory-policy=0 --variant --tier1-memory-policy=64 --variant --tier1-memory-policy=128 --variant --tier1-memory-policy=256"
for k in ${ROUNDS:-1 2}; do
  $X timeout -k 5 600 bash -c "taskset -c 2 $C measure-compile --runs 7 $VA -- $ST > st-a-$k.txt 2>&1; echo \$? >> st-a-$k.txt"
  $X timeout -k 5 600 bash -c "taskset -c 2 $C measure-compile --runs 7 $VB -- $ST > st-b-$k.txt 2>&1; echo \$? >> st-b-$k.txt"
  $X timeout -k 5 600 bash -c "taskset -c 2 $C measure-compile --runs 7 $VA -- $LUA > lua-a-$k.txt 2>&1; echo \$? >> lua-a-$k.txt"
done
$X timeout -k 5 600 bash -c "cd $OUT; for r in 1 2 3; do for p in 0 960 512 64 128 256; do BUSTER_MEMORY_POLICY=\$p BUSTER_MEMORY_REPORT=$OUT/report-p\$p-\$r.txt taskset -c 2 $C --tier1-passes=+memory $ST -o /dev/shm/2826-x.o; done; done; rm -f /dev/shm/2826-x.o"
echo run3 done > $OUT/done
