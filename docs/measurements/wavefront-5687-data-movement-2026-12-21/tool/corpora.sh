#!/usr/bin/env bash
# corpora.sh: trace each corpus unit with the stage-marked driver, objects overwritten in place on tmpfs.
set -euo pipefail
S=$(cd -- "$(dirname -- "$0")/.." && pwd)
C=$S/inputs/corpus
O=/dev/shm/wftrace
mkdir -p "$O"
RES=$(clang -print-resource-dir)
SQL="-c -w -I$C/sqlite -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION"
LUA="-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c"
MUSL="-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include -c"
RAD="-c -w -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 -DBUILD_GIT_HASH=\"5b0d5f6\" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I/usr/include/freetype2 -I/usr/include/libpng16 -isystem $RES/include -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include"
one() { # name dir flags... -- file
    local name=$1 dir=$2; shift 2
    ( cd "$dir"
      "$S/bin/wf-cc" "$@" -o "$O/$name.o"                       # the object exists before the traced run
      cp "$O/$name.o" "$O/$name.ref.o"
      "$S/dl/sde/pinkit/pin" -t "$S/pintool/obj-intel64/memtrace.so" -o "$S/out/$name" -slots "$S/harness/slots_wf-cc-trace.txt" -srcslot 0x5f6668 -- "$S/bin/wf-cc-trace" "$@" -o "$O/$name.o"
      cmp "$O/$name.o" "$O/$name.ref.o" )
    # text bytes that entered: the mapped main file plus what read() returned (the stage marker's 24-byte reads excluded)
    local src
    src=$(perl -ane 'if ($F[1]==0 && hex($F[4])!=24) { $b+=hex($F[8]) if hex($F[8]) < 2**62 } if ($F[1]==9 && hex($F[5])==0x12 && hex($F[6])<2**31) { $b+=hex($F[3]) } END{print $b}' "$S/out/$name.sys")
    echo "$name src_bytes=$src"
    echo "$src" > "$S/out/$name.src"
    "$S/bin/analyze" "$S/out/$name" "$S/harness/engine_layout_wf-cc-trace.txt" "$S/harness/tile_layout.txt" "$S/harness/nm_wf-cc-trace.txt" "$(nm "$S/bin/wf-cc-trace" | awk '$3=="eng"{print $1}')" "$src" 60 > "$S/out/$name.report.tsv"
}
one sqlite3 "$S" $SQL "$C/sqlite/sqlite3.c"
one shell "$S" $SQL "$C/sqlite/shell.c"
one lua_lvm "$S" $LUA "$S/inputs/lua/src/lvm.c"
one lua_lapi "$S" $LUA "$S/inputs/lua/src/lapi.c"
one musl_vfprintf "$S" $MUSL "$C/libc/musl/src/stdio/vfprintf.c"
one ctest_00150 "$S" -c -w "$S/inputs/c-testsuite/tests/single-exec/00150.c"
eval "one raddbg \"$S/inputs/raddebugger/build\" $RAD ../src/raddbg/raddbg_main.c"
