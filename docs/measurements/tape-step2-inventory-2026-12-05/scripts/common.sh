#!/bin/bash
# Shared settings of #3817 step 2's inventory (2026-12-05): which units the tape path leaves on buster main at COMMIT,
# and why, over tests/, c-testsuite, musl, Lua and SQLite. Counts only, no timings; every run under the 9700X's lock.
# W holds the two trees (main, and main with census.patch), the work directories and the results.
# O is compiler-comparison-2026-11-30's harness, whose Lua 5.4.8 sources #3820's switch record compiled too.
W=$HOME/buster-fast-bench/3817-step2-claude
COMMIT=3866c56df05054e3baeeaccda147d3391453923c
CTS_COMMIT=5c7275656d751de0e68b2d340a95b5681858ed07
CORPUS=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
O=$HOME/buster-fast-bench/compare-claude-hlhm2c
SQLITE=$CORPUS/sqlite
MUSL=$CORPUS/libc/musl
MUSLGEN=$CORPUS/musl-generated
LUA=$O/inputs/lua-5.4.8/src
MAIN=$W/main/build/compiler
CENSUS=$W/census/build/compiler
JOBS=8
LOCK=$HOME/buster-fast-bench/exclusive.sh
export EXCLUSIVE_OWNER=3817-step2-claude
export EXCLUSIVE_TITLE="buster#3817 step 2: the tape path's units left, by reason (untimed counts)"
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3817
# The step-0 gate's options (tools/ci/correctness.tests' tape differential rows): the frozen corpus's pinned
# predefines and headers, so that tests/'s and c-testsuite's counts are every host's.
PINNED="--predefines $CORPUS/provenance/gnu17-pinned-predefines.txt --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc -isystem $CORPUS/headers/usr/lib/clang/23/include -isystem $CORPUS/headers/usr/local/include -isystem $CORPUS/headers/usr/include"
flags_of() # corpus -> the options of each of its compiles (#3820's switch record's for sqlite, lua and musl; self.sh's)
{
    case $1 in
        tests|cts) echo $PINNED ;;
        sqlite) echo -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$SQLITE -I$O/inputs ;;
        lua) echo -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX ;;
        self) cat $W/lists/self.flags ;;
        musl) echo -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$MUSL/arch/x86_64 -I$MUSL/arch/generic -I$MUSLGEN/obj/src/internal -I$MUSL/src/include -I$MUSL/src/internal -I$MUSLGEN/obj/include -I$MUSL/include ;;
    esac
}
snapshot() { echo "== $1 $(date -Is) loadavg $(cat /proc/loadavg)"; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8; }
