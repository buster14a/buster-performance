#!/bin/sh
# #5372: objects of main (a00a9e09) and the branch, compared on the gate corpora.
set -u
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658; K=~/buster-fast-bench/4961-fable52/corpora
M=/dev/shm/wf_gates_5372_base/buster-wf-cc
B=${PEAKBIN:-/dev/shm/wf_gates_5372_head/buster-wf-cc}
O=/dev/shm/5372-ident; rm -rf $O; mkdir -p $O/m $O/b
n=0; d=0; f=0
one() { # name args...
    nm=$1; shift
    n=$((n+1))
    $M "$@" -o $O/m/$nm.o 2>/dev/null; rm=$?
    $B "$@" -o $O/b/$nm.o 2>/dev/null; rb=$?
    if [ $rm -ne $rb ]; then echo "status differs: $nm ($rm vs $rb)"; d=$((d+1)); return; fi
    if [ $rm -ne 0 ]; then f=$((f+1)); return; fi
    cmp -s $O/m/$nm.o $O/b/$nm.o || { echo "object differs: $nm"; d=$((d+1)); }
}
SQ="-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION"
one sqlite3 -w -I$C/sqlite $SQ -c $C/sqlite/sqlite3.c
one shell -w -I$C/sqlite $SQ -c $C/sqlite/shell.c
for x in $K/lua-src/*.c; do one lua_$(basename $x .c) -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $x; done
for x in $K/ctest/*.c; do one ct_$(basename $x .c) -w -c $x; done
MI="-I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include"
for x in $(find $C/libc/musl/src -name "*.c" | sort); do one musl_$(echo ${x#$C/libc/musl/src/} | tr / _) -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 $MI -c $x; done
echo "units: $n, differing: $d, failing in both: $f"
rm -rf $O
