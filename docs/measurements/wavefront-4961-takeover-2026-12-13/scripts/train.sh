#!/usr/bin/env bash
# usage: train.sh BINARY : one run over the training set (Lua 33 units, RAD raddbg_main, shell.c, 200 musl units); never sqlite3.c
set -uo pipefail
bin="$1"
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
L=$HOME/buster-fast-bench/wf-m1/corpora/lua-5.4.8/src
R=$HOME/buster-fast-bench/wf-vs-tape-agy/rad/raddebugger-tape-5b0d5f6
S=$(mktemp -d /dev/shm/wftrain.XXXXXX); trap "rm -rf $S" EXIT
for f in $L/*.c; do "$bin" -c -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX "$f" -o $S/l.o; done
"$bin" -c -w -I$C/sqlite $C/sqlite/shell.c -o $S/s.o
( cd $R/raddebugger/build && "$bin" -c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 "-DBUILD_GIT_HASH=\"5b0d5f6\"" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system ../src/raddbg/raddbg_main.c -o $S/r.o )
M=$C/libc/musl
n=0
for f in $(find $M/src -name "*.c" | sort | awk "NR % 6 == 0" | head -200); do
  "$bin" -c -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$M/arch/x86_64 -I$M/arch/generic -I$C/musl-generated/obj/src/internal -I$M/src/include -I$M/src/internal -I$C/musl-generated/obj/include -I$M/include "$f" -o $S/m.o && n=$((n+1))
done
echo "trained: lua 33, shell.c, raddbg_main, musl $n"
