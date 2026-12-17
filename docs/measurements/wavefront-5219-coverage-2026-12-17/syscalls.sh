#!/usr/bin/env bash
# Run from the directory with the two binaries. Each invocation gets its own lock.
set -euo pipefail
export LC_ALL=C
root=$PWD
host=$HOME/buster-fast-bench
c=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
fixtures=$host/wf-ceiling-agy/corpora
name=$1
case "$name" in
    sqlite3|shell) args=("-I$c/sqlite" "$c/sqlite/$name.c") ;;
    radbin|lnk|raddbg)
        case "$name" in
           lnk) unit=linker/lnk ;;
           *) unit="$name/${name}_main" ;;
        esac
        args=(-O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES
              -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"'
              -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103
              -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16
              -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system
              "../src/$unit.c")
        ;;
    lua33)
        args=(-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX --preamble-stats)
        for f in "$fixtures/lua/lua-5.4.8/src/"*.c; do
            if [[ ${f##*/} != luac.c ]]; then args+=("$f"); fi
        done
        ;;
    musl1336)
        m=$c/libc/musl
        args=(-std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 "-I$m/arch/x86_64" "-I$m/arch/generic"
              "-I$c/musl-generated/obj/src/internal" "-I$m/src/include" "-I$m/src/internal"
              "-I$c/musl-generated/obj/include" "-I$m/include" --preamble-stats)
        declare -A seen=()
        for f in "$m/src/"*/x86_64/*.c "$m/src/"*/*.c; do
            base=${f##*/}
            if [[ ! -v "seen[$base]" ]]; then
                args+=("$f")
                seen[$base]=1
            fi
        done
        ;;
    *) exit 2 ;;
esac
out=$root/trace-$name
mkdir "$out"
cd "$out"
for mode in fresh overwrite; do
    echo "$mode"
    "$host/exclusive.sh" timeout 30 taskset -c 2 strace -c -U calls,errors,name "$root/control" -c -w "${args[@]}"
    diff -qr "$root/out-$name-control" "$out"
done
