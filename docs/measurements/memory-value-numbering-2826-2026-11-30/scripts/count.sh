#!/bin/bash
# count.sh TAG ENV...: build Lua and speedtest1 with +memory under ENV, callgrind the five scripts and speedtest1
set -u
tag=$1; shift
W=/home/user/corpus-work/w; cd $W
L=/home/user/corpus-work/inputs/lua-5.4.8/src
SRCS=$(for s in lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit lua; do echo $L/$s.c; done)
C=${COMPILER:-/home/user/buster/build/compiler}
SQ=/home/user/corpus-work/corpus/sqlite
F="-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$SQ -I/home/user/corpus-work/inputs"
env "$@" $C --tier1 -fno-asynchronous-unwind-tables ${PASSES:---tier1-passes=+memory} -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -o lua-$tag $SRCS -lm -ldl || exit 1
env "$@" $C --tier1 -fno-asynchronous-unwind-tables ${PASSES:---tier1-passes=+memory} $F -o st-$tag speedtest1-unity.c -lm || exit 1
S=/home/user/buster-performance/docs/measurements/tier1-reciprocal-141-2026-11-01/9700x/lua
for sc in arithmetic calls tables strings closures; do valgrind --tool=callgrind --callgrind-out-file=cg-$sc-$tag.out ./lua-$tag $S/$sc.lua > out-$sc-$tag.txt 2>/dev/null & done
(mkdir -p run-$tag && cd run-$tag && rm -f * && valgrind --tool=callgrind --dump-instr=yes --callgrind-out-file=../cgi-st-$tag.out ../st-$tag --shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1 > out.txt 2> err.txt) &
wait
