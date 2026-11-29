#!/bin/bash
# buster#2829 (PR #3759), phase 2: head rebuilt at the store-scan fix; #2743's kernels built by clang, main and head at
# znver5 and x86-64; speedtest1's and Lua's objects compiled by main and head at both targets. Each under its own hold.
set -u
R=~/buster-fast-bench/2829-claude
cd $R || exit 1
export EXCLUSIVE_OWNER=claude-2829 EXCLUSIVE_TITLE="buster #2829: floating memory operands (PR #3759)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/3759
LOCK=~/buster-fast-bench/exclusive.sh
step() { echo "$(date -u +%FT%TZ) $*" >> $R/progress.txt; }
HEAD_SHA=$1
git -C repo fetch -q origin claude/laughing-dirac-cwv1fa
git -C head checkout -q --detach $HEAD_SHA
git -C head rev-parse HEAD > head.sha
$LOCK bash -c "cd $R/head && BUSTER_DEBUG_INFO=0 timeout 1500 ./build.sh --config Release" > $R/build-head2.log 2>&1
step "rebuilt head $(cat head.sha): $?"
export CLANG=$(ls -d ~/.cache/buster/benchpress-clang/*/bin/clang | head -1)
export BASE=$R/base/build/compiler HEAD=$R/head/build/compiler
sha256sum $BASE $HEAD $CLANG > compilers.sha256
for MARCH in znver5 x86-64; do
    $LOCK bash -c "timeout 1200 $R/loops/build-kernels.sh $MARCH" > $R/loops/build-$MARCH.log 2>&1
    step "kernels built $MARCH: $?"
done
mkdir -p programs
printf '#include "sqlite3.c"\n#define randomFunc speedtest1_randomFunc\n#include "speedtest1.c"\n' > programs/speedtest1-unity.c
SQLITE=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
LUA="lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit lua"
for side in base head; do
    for MARCH in znver5 x86-64; do
        O=$R/programs/$side-$MARCH
        mkdir -p $O
        C=$R/$side/build/compiler
        $LOCK bash -c "cd $R/programs && timeout 600 $C --tier1 -fno-asynchronous-unwind-tables -march=$MARCH -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$SQLITE -I$R/inputs -c -o $O/speedtest1.o speedtest1-unity.c && for s in $LUA; do timeout 120 $C --tier1 -fno-asynchronous-unwind-tables -march=$MARCH -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c -o $O/\$s.o $R/inputs/lua-src/\$s.c || exit 1; done" > $O/build.log 2>&1
        step "objects $side $MARCH: $?"
    done
done
step "phase2 done"
