#!/usr/bin/env bash
# parity.sh BASE CAND: compile every unit of the local corpora with two lean drivers and compare the objects byte by byte.
# Units that the base driver refuses are counted apart; both drivers must then refuse alike.
set -uo pipefail
S=$(cd -- "$(dirname -- "$0")/.." && pwd)
C=$S/inputs/corpus
base=$1; cand=$2
O=/dev/shm/ts/parity$$; rm -rf "$O"; mkdir -p "$O"
RES=$(clang -print-resource-dir)
MH="-nostdinc -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/include -I$C/libc/musl/include"
SQL="-c -w $MH -I$C/sqlite -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION"
LUA="-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c"
MUSL="-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include -c"
RAD="-c -w -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 -DBUILD_GIT_HASH=\"5b0d5f6\" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I/usr/include/freetype2 -I/usr/include/libpng16 -isystem $RES/include -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include"
same=0; diff=0; refused=0; refdiff=0
one() { # flags file
    local a b
    rm -f "$O/a.o" "$O/b.o"
    eval "\"$base\" $1 \"$2\" -o $O/a.o" > /dev/null 2>&1; a=$?
    eval "\"$cand\" $1 \"$2\" -o $O/b.o" > /dev/null 2>&1; b=$?
    if [ $a -ne 0 ] || [ ! -f "$O/a.o" ]; then
        refused=$((refused + 1)); [ $a -eq $b ] || { refdiff=$((refdiff + 1)); echo "refusal differs: $2"; }
    elif cmp -s "$O/a.o" "$O/b.o"; then same=$((same + 1)); else diff=$((diff + 1)); echo "DIFFERENT: $2"; fi
}
one "$SQL" "$C/sqlite/sqlite3.c"; one "$SQL" "$C/sqlite/shell.c"
for f in "$S"/inputs/lua/src/*.c; do one "$LUA" "$f"; done
for f in $(find "$C/libc/musl/src" -name '*.c' ! -name zz_unit.c | sort); do one "$MUSL" "$f"; done
for f in "$S"/inputs/c-testsuite/tests/single-exec/*.c; do one "-c -w" "$f"; done
(cd "$S/inputs/raddebugger/build" && one "$RAD" ../src/raddbg/raddbg_main.c)
echo "identical $same different $diff refused-by-base $refused refusal-differs $refdiff"
rm -rf "$O"
[ $diff -eq 0 ] && [ $refdiff -eq 0 ]
