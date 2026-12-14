#!/bin/bash
# usage: compare.sh BASE HEAD OUTDIR
# Compiles sqlite3.c, the c-testsuite subset, a musl sample and the compiler's main.c with --tier1 -O2 by both compilers,
# under several pass sets, targets and -g, and compares the objects byte for byte.
set -u
base=$1; head=$2; out=$3
S=/tmp/claude-0/-home-user/91f3cc9a-6732-5d15-883c-dc74c77503d6/scratchpad
C=$S/corpus
R=/home/user/buster
mkdir -p "$out"
sqlite=(--predefines $C/provenance/gnu17-pinned-predefines.txt --target=x86_64-linux-gnu -std=gnu17 -nostdinc -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include)
musl="$C/libc/musl"
muslflags=(--target=x86_64-linux-gnu -std=c99 -ffreestanding -nostdinc -D_XOPEN_SOURCE=700 -Os -I "$musl/arch/x86_64" -I "$musl/arch/generic" -I "$C/musl-generated/obj/src/internal" -I "$musl/src/include" -I "$musl/src/internal" -I "$C/musl-generated/obj/include" -I "$musl/include")
same=0; differ=0; failed=0; both=0
compare() {
    local name=$1; shift
    "$base" "$@" -o "$out/base.o" > "$out/base.err" 2>&1; local bs=$?
    "$head" "$@" -o "$out/head.o" > "$out/head.err" 2>&1; local hs=$?
    if [ $bs -ne $hs ]; then echo "STATUS $name base=$bs head=$hs"; failed=$((failed+1)); return; fi
    if [ $bs -ne 0 ]; then echo "BOTHFAIL $name"; both=$((both+1)); return; fi
    if cmp -s "$out/base.o" "$out/head.o"; then same=$((same+1)); else echo "DIFFER $name"; differ=$((differ+1)); fi
}
for passes in "" "--tier1-passes=+licm" "--tier1-passes=-vectorize" "--tier1-passes=+licm,+unroll"; do
    for march in znver5 x86-64; do
        for g in "" "-g"; do
            compare "sqlite3 $passes $march $g" "${sqlite[@]}" -march=$march --tier1 -O2 $passes $g -c $C/sqlite/sqlite3.c
        done
    done
done
for passes in "" "--tier1-passes=+licm"; do
    for g in "" "-g"; do
        compare "main.c $passes $g" -march=znver5 -I/home/user/buster/src -fwrapv -funsigned-char -DBUSTER_COMPLETE_DRIVER=1 --tier1 -O2 $passes $g -c $R/src/buster/compiler/main.c
    done
done
for t in $(sed -n 's|^\([0-9][0-9]*\)$|\1|p' $R/tests/c-testsuite/subset.txt); do
    for passes in "" "--tier1-passes=+licm"; do
        compare "c-testsuite $t $passes" --tier1 -O2 $passes -c $R/build/c-testsuite/tests/single-exec/$t.c
    done
done
for src in "$musl"/src/string/*.c "$musl"/src/stdio/*.c "$musl"/src/math/*.c; do
    compare "musl $(basename $src) +licm" "${muslflags[@]}" -march=znver5 --tier1 --tier1-passes=+licm -c "$src"
done
echo "same=$same differ=$differ failed=$failed bothfail=$both"
