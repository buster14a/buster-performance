#!/bin/bash
# corpora.sh DRIVER OUTDIR [FLAG...]: compiles every corpus unit with DRIVER, objects below OUTDIR.
set -u
. /tmp/claude-0/s/828884553907/scratchpad/env.sh
drv=$1; out=$2; shift 2
[ -x "$drv" ] || { echo "no driver $drv"; exit 2; }
I=/home/user/wf-inputs; C=$I/corpus; rm -rf "$out"; mkdir -p "$out"/{sqlite,lua,musl,ctest,rad} "$I/raddebugger/build" "$I/raddebugger/local"
mapfile -t lua < <(ls $I/lua/src/*.c | grep -v /luac.c)
mapfile -t musl < <( { ls $C/libc/musl/src/*/x86_64/*.c; ls $C/libc/musl/src/*/*.c; } | awk -F/ '!s[$NF]++')
mapfile -t ct < <(ls $I/c-testsuite/tests/single-exec/*.c)
( cd "$out/sqlite" && "$drv" "$@" -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$C/sqlite $C/sqlite/sqlite3.c -o sqlite3.o && "$drv" "$@" -w -c -I$C/sqlite $C/sqlite/shell.c -o shell.o ) || echo "FAILED sqlite"
( cd "$out/lua" && "$drv" "$@" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${lua[@]}" ) || echo "FAILED lua"
( cd "$out/musl" && "$drv" "$@" -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include -c "${musl[@]}" ) || echo "FAILED musl"
( cd "$out/ctest" && "$drv" "$@" -w -c "${ct[@]}" ) || echo "FAILED ctest"
R="-c -w -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 -DBUILD_GIT_HASH=\"5b0d5f6\" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local $(pkg-config --cflags freetype2) -isystem /usr/lib/clang/23/include -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include"
( cd $I/raddebugger/build; for u in raddbg/raddbg_main radbin/radbin_main linker/lnk; do "$drv" "$@" $R ../src/$u.c -o "$out/rad/$(basename $u).o" || echo "FAILED $u"; done )
LC_ALL=C sed -i -E "s/[0-2][0-9]:[0-5][0-9]:[0-5][0-9]\x00/HH:MM:SS\x00/g" "$out/rad/lnk.o" # __TIME__
echo "$(find "$out" -name '*.o' | wc -l) objects in $out"
