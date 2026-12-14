#!/bin/bash
# g1-cw.sh: buster#4248, G1's code half after the branch's third slice and its merge of main: every unit of musl's
# workload list (compiler-comparison-2026-11-30's 1,355 units and mallocng), Lua 5.4.8's src/*.c and SQLite's two
# files compiled by main's build (g2/main, 6f306817) and the branch's head (g2/final), each with its own options as
# the gates have them; the objects compared byte for byte. One hold, under timeout.
set -uo pipefail
unset SOURCE_DATE_EPOCH BUSTER_NO_TAPE BUSTER_TEST_TAPE_BAILS
W=$HOME/buster-fast-bench/4248-claude-1nkt0q
G=$W/g2
R=$W/g1-cw
CORPUS=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
LUA=$HOME/buster-fast-bench/2042-claude/inputs/lua-5.4.8
export EXCLUSIVE_OWNER=4248-claude-1nkt0q
export EXCLUSIVE_TITLE="buster#4248 (tape parity, pragmas): G1's code half, musl's, Lua's and SQLite's objects by main and the branch"
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4248
LOCK=$HOME/buster-fast-bench/exclusive.sh
rm -rf $R; mkdir -p $R
compile()
{
    local side=$1 C=$G/$1/build/compiler
    local MUSL=$CORPUS/libc/musl MUSLGEN=$CORPUS/musl-generated
    local MF="-std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$MUSL/arch/x86_64 -I$MUSL/arch/generic -I$MUSLGEN/obj/src/internal -I$MUSL/src/include -I$MUSL/src/internal -I$MUSLGEN/obj/include -I$MUSL/include"
    mkdir -p $R/$side/musl $R/$side/lua $R/$side/sqlite
    (cd $MUSL && { cat $W/musl.units; ls src/malloc/mallocng/*.c; } | xargs -P8 -I{} sh -c "$C $MF -c {} -o $R/$side/musl/\$(echo {} | tr / _).o 2> /dev/null || echo 'failed {}'") > $R/compile-$side.log
    (cd $LUA/src && ls *.c | xargs -P8 -I{} sh -c "$C -std=gnu99 -O2 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c {} -o $R/$side/lua/{}.o 2> /dev/null || echo 'failed lua {}'") >> $R/compile-$side.log
    local SQ="-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$CORPUS/sqlite"
    for f in sqlite3 shell; do $C -c $SQ $CORPUS/sqlite/$f.c -o $R/$side/sqlite/$f.o 2> /dev/null || echo "failed sqlite $f" >> $R/compile-$side.log; done
}
run()
{
    head -1 /var/lib/buster-9700x/owner
    for side in main final; do compile $side; done
    for kind in musl lua sqlite; do
        total=0; same=0; : > $R/differ-$kind.txt
        for o in $R/main/$kind/*.o; do
            total=$((total + 1))
            if cmp -s $o $R/final/$kind/$(basename $o); then same=$((same + 1)); else basename $o >> $R/differ-$kind.txt; fi
        done
        echo "$kind: $total objects, $same the same bytes, $(wc -l < $R/differ-$kind.txt) differ" >> $R/summary.txt
    done
    for side in main final; do echo "$side $(grep -c . $R/compile-$side.log) failed compiles" >> $R/summary.txt; done
    { git -C $G/main rev-parse HEAD; git -C $G/final rev-parse HEAD; sha256sum $G/main/build/compiler $G/final/build/compiler; } >> $R/summary.txt
}
export -f compile run
export G R W CORPUS LUA
cp $W/musl.units $R/ 2> /dev/null
$LOCK timeout -k 5 300 bash -c run > $R/run.log 2>&1
echo g1-done >> $R/run.log
